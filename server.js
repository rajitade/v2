// Small Node.js bridge between the browser and the C++ engine.
// All flight calculations and input validation happen in C++.
const http = require('http');
const fs = require('fs');
const path = require('path');
const { execFile } = require('child_process');

const root = __dirname;
const executable = path.join(root, 'build', process.platform === 'win32' ? 'aeroglide.exe' : 'aeroglide');
const port = Number(process.env.PORT) || 8765;
const inputFile = 'results/web_input.csv';           // generated; not a preset
const keys = ['x', 'y', 'altitude', 'airspeed', 'glideRatio', 'landingSpeed',
              'braking', 'windSpeed', 'windFrom', 'clearance'];  // = scenario CSV columns 1-10
const types = { '.html': 'text/html', '.css': 'text/css', '.js': 'application/javascript' };
let running = false;                                  // one simulation at a time

function send(res, status, type, data) {
  res.writeHead(status, { 'Content-Type': type, 'Cache-Control': 'no-store' });
  res.end(data);
}
const json = (res, status, obj) => send(res, status, 'application/json', JSON.stringify(obj));
const csv = (text) => text.trim().split(/\r?\n/).slice(1).filter(Boolean).map(parseLine);

// Splits one CSV line; understands "quoted, fields" written by the C++ engine.
function parseLine(line) {
  const out = []; let cur = ''; let quoted = false;
  for (let i = 0; i < line.length; i++) {
    const c = line[i];
    if (quoted) {
      if (c === '"' && line[i + 1] === '"') { cur += '"'; i++; }
      else if (c === '"') quoted = false;
      else cur += c;
    } else if (c === '"') quoted = true;
    else if (c === ',') { out.push(cur); cur = ''; }
    else cur += c;
  }
  out.push(cur);
  return out;
}

// Preset names come from the files in scenarios/, so a new CSV appears automatically.
const presets = () => fs.readdirSync(path.join(root, 'scenarios'))
  .filter((f) => /^[a-z0-9_]+\.csv$/.test(f)).map((f) => f.slice(0, -4)).sort();

function runEngine(res) {
  execFile(executable, [root, inputFile], { cwd: root, timeout: 10000 }, (err, stdout, stderr) => {
    running = false;
    if (err) {
      const message = err.code === 'ENOENT'
        ? 'C++ engine not built. Run: cmake -S . -B build && cmake --build build'
        : (stderr || err.message).replace(/^ERROR:\s*/, '').trim();
      return json(res, 400, { error: message });
    }
    try {
      json(res, 200, {
        results: csv(fs.readFileSync(path.join(root, 'results/simulation_results.csv'), 'utf8')),
        trajectory: csv(fs.readFileSync(path.join(root, 'results/trajectory.csv'), 'utf8')),
      });
    } catch (e) { json(res, 500, { error: 'Could not read engine results' }); }
  });
}

function handleRun(req, res) {
  let body = '';
  req.on('data', (chunk) => {
    body += chunk;
    if (body.length > 4000) { json(res, 413, { error: 'Request too large' }); req.destroy(); }
  });
  req.on('end', () => {
    if (res.writableEnded) return;
    let values;
    try {
      const input = JSON.parse(body);
      values = keys.map((k) => Number(input[k]));
      if (values.some((v) => !Number.isFinite(v))) throw new Error();
    } catch (e) { return json(res, 400, { error: 'All ten inputs must be valid numbers' }); }
    if (running) return json(res, 429, { error: 'A simulation is already running' });
    running = true;
    try {
      fs.mkdirSync(path.join(root, 'results'), { recursive: true });
      fs.writeFileSync(path.join(root, inputFile),
        'name,x_m,y_m,altitude_m,airspeed_mps,glide_ratio,landing_speed_mps,braking_mps2,' +
        'wind_speed_mps,wind_from_deg,clearance_m\nweb_input,' + values.join(',') + '\n');
    } catch (e) { running = false; return json(res, 500, { error: 'Could not write input file' }); }
    runEngine(res);
  });
}

http.createServer((req, res) => {
  const url = new URL(req.url, 'http://localhost');
  const name = url.pathname === '/' ? '/index.html' : url.pathname;

  if (req.method === 'GET' && types[path.extname(name)] && ['/index.html', '/style.css', '/script.js'].includes(name)) {
    return fs.readFile(path.join(root, 'gui', name), (err, data) =>
      err ? send(res, 404, 'text/plain', 'Not found') : send(res, 200, types[path.extname(name)], data));
  }
  if (req.method === 'GET' && url.pathname === '/api/scenarios') return json(res, 200, presets());
  if (req.method === 'GET' && url.pathname === '/api/scenario') {
    const preset = url.searchParams.get('name');
    if (!presets().includes(preset)) return send(res, 400, 'text/plain', 'Unknown scenario');
    return send(res, 200, 'text/plain', fs.readFileSync(path.join(root, 'scenarios', preset + '.csv'), 'utf8'));
  }
  if (req.method === 'GET' && url.pathname === '/api/map') {
    const read = (f) => csv(fs.readFileSync(path.join(root, 'data', f), 'utf8'));
    return json(res, 200, { runways: read('runways.csv'), obstacles: read('obstacles.csv'), terrain: read('terrain.csv') });
  }
  if (req.method === 'POST' && url.pathname === '/api/run') return handleRun(req, res);
  send(res, 404, 'text/plain', 'Not found');
}).listen(port, '127.0.0.1', () => console.log('AeroGlide: http://localhost:' + port));
