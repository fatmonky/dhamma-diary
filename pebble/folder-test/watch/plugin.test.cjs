// node --test plugin.test.cjs : the plugin against an in-memory folder.
const test = require('node:test'), assert = require('node:assert'), fs = require('node:fs'), vm = require('node:vm');
function load(files, opts = {}) {
  const store = opts.unpicked ? {} : { folder: 'id1' }, h = {};
  const dir = {
    name: 'Folder Test', kind: 'directory',
    keys: () => ({ next: async () => { if (opts.lost) throw Object.assign(new Error('no longer available'), { name: 'NotAllowedError' }); return { done: false, value: Object.keys(files)[0] || 'x' }; } }),
    async getFileHandle(name, o) {
      if (!(name in files)) { if (!(o && o.create)) throw Object.assign(new Error(name), { name: 'NotFoundError' }); files[name] = ''; }
      return {
        getFile: async () => ({ text: async () => files[name] }),
        createWritable: async () => { let b = ''; return { write: async (s) => { b += s; }, close: async () => { files[name] = opts.corrupt ? 'x' : b; } }; },
      };
    },
    async *entries() { for (const n of Object.keys(files)) yield [n, { kind: 'file' }]; },
  };
  // What the Pebble app returns when it can't look at the folder: a file handle, no reason given.
  const mislabelled = { name: 'Folder Test', kind: 'file', getFile: async () => { throw Object.assign(new Error('look failed'), { name: 'NotFoundError' }); }, queryPermission: async () => 'denied' };
  const Pebble = {
    registerActionHandler: (f) => { h.action = f; }, registerConfigHandler: (f) => { h.config = f; },
    fileSystem: { getHandle: async () => { if (opts.withdrawn) throw Object.assign(new Error('gone'), { name: 'NotAllowedError' }); return opts.lost || opts.mislabelled ? mislabelled : dir; } },
  };
  vm.runInNewContext(fs.readFileSync(__dirname + '/plugin.js', 'utf8'), {
    Pebble, FileSystemDirectoryHandle: function () { return dir; }, console: { log() {} }, localStorage: { getItem: (k) => store[k] ?? null, setItem: (k, v) => { store[k] = v; } }, Date, JSON,
  });
  return {
    act: (action, args = {}) => new Promise((r) => h.action({ action, args }, { ok: (x) => r({ ok: true, ...x }), error: (code, message) => r({ ok: false, code, message }) })),
    conf: (m) => new Promise((r) => h.config(m, r)),
  };
}
test('saves a log once however often it is sent', async () => {
  const files = {}, p = load(files);
  for (let i = 0; i < 2; i++) assert.equal((await p.act('save_log', { id: 3, time: 100, firmware: '4.48.3' })).ok, true);
  assert.deepEqual(Object.keys(files), ['log-100-3.json']);
  assert.equal(JSON.parse(files['log-100-3.json']).firmware, '4.48.3');
});
test('reads the message', async () => assert.equal((await load({ 'today.txt': 'hi' }).act('read_today')).text, 'hi'));
test('reports failures instead of saying saved', async () => {
  assert.match((await load({}, { unpicked: true }).act('save_log', { id: 1, time: 1 })).message, /no folder picked/);
  assert.match((await load({}, { withdrawn: true }).act('save_log', { id: 1, time: 1 })).message, /NotAllowedError/);
  assert.match((await load({}, { corrupt: true }).act('save_log', { id: 1, time: 1 })).message, /did not read back/);
  assert.match((await load({}).act('read_today')).message, /NotFoundError/);
});
test('settings page picks a folder and lists it', async () => {
  const r = await load({ 'today.txt': 'hi' }, { unpicked: true }).conf({ type: 'setFolder', id: 'id1' });
  assert.equal(r.ok, true); assert.equal(r.today, 'hi'); assert.equal(r.files.join(), 'today.txt');
});
test('says why when the app hands back a file instead of the folder', async () => {
  const r = await load({}, { lost: true }).act('save_log', { id: 1, time: 1 });
  assert.equal(r.ok, false); assert.match(r.message, /^NoFolder: NotAllowedError: no longer available/);
});
test('still saves when only the label is wrong', async () => {
  const files = {}; assert.equal((await load(files, { mislabelled: true }).act('save_log', { id: 2, time: 5 })).ok, true);
  assert.deepEqual(Object.keys(files), ['log-5-2.json']);
});
