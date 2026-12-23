// Throwaway test plugin. Writes one file per log, and reads today.txt, in the folder picked on
// config.html. One file per log, named by its ID, so sending a log twice can't make two.
var FOLDER = 'folder';

function reason(e) {
  return ((e && (e.name || e.code)) || 'Error') + ': ' + ((e && e.message) || String(e));
}

async function attempt(work) {
  try { return String(await work()); } catch (e) { return reason(e); }
}

// If the Pebble app can't look at the picked folder, it hides why and hands back a *file* handle
// (PluginFileAccess.handleInfo in app 2.2.0.5). Ask again in ways that do report the reason.
async function probe(handle, id) {
  var direct = new FileSystemDirectoryHandle(id, handle.name, []);
  return {
    look: await attempt(async function () { await handle.getFile(); return 'is a file'; }),
    list: await attempt(async function () { var n = await direct.keys().next(); return n.done ? 'empty' : 'ok, first is ' + n.value; }),
    read: await attempt(function () { return handle.queryPermission({ mode: 'read' }); }),
    write: await attempt(function () { return handle.queryPermission({ mode: 'readwrite' }); }),
    id: id
  };
}

var note = '';   // set when the direct route had to be used

async function folder() {
  var id = localStorage.getItem(FOLDER);
  if (!id) throw new Error('no folder picked yet');
  note = '';
  var handle = await Pebble.fileSystem.getHandle(id);
  if (handle.kind === 'directory') return handle;
  var found = await probe(handle, id);
  if (found.list.indexOf('ok') === 0) {
    note = 'opened directly: ' + JSON.stringify(found);
    return new FileSystemDirectoryHandle(id, handle.name, []);
  }
  // The watch shows only the start of this, so the reason comes first.
  var e = new Error(found.list + ' | look ' + found.look + ' | read ' + found.read + ' write ' + found.write + ' | ' + id);
  e.name = 'NoFolder';
  throw e;
}

async function readText(dir, name) {
  return (await (await dir.getFileHandle(name)).getFile()).text();
}

async function saveLog(args) {
  var dir = await folder();
  var name = 'log-' + args.time + '-' + args.id + '.json';
  var body = JSON.stringify({ id: args.id, time: args.time, savedAt: Date.now(), firmware: args.firmware || '' });
  var writable = await (await dir.getFileHandle(name, { create: true })).createWritable();
  await writable.write(body);
  await writable.close();
  // Only report "saved" once the file reads back the same.
  if ((await readText(dir, name)) !== body) throw new Error('file did not read back');
  return name;
}

Pebble.registerActionHandler(async function (request, respond) {
  try {
    if (request.action === 'save_log') return respond.ok({ text: await saveLog(request.args) });
    if (request.action === 'read_today') return respond.ok({ text: await readText(await folder(), 'today.txt') });
    respond.error('INVALID_REQUEST');
  } catch (e) {
    console.log('plugin ' + request.action + ' failed: ' + reason(e));
    respond.error('UNKNOWN', reason(e));
  }
});

Pebble.registerConfigHandler(async function (message, respond) {
  try {
    if (message.type === 'setFolder') localStorage.setItem(FOLDER, message.id);
    var dir = await folder();
    var names = [];
    for await (var entry of dir.entries()) names.push(entry[0]);
    var today = await readText(dir, 'today.txt').catch(reason);
    respond({ ok: true, name: dir.name, files: names.sort(), today: today, note: note });
  } catch (e) {
    respond({ ok: false, error: reason(e) });
  }
});
