// Throwaway test plugin. Writes one file per log, and reads today.txt, in the folder picked on
// config.html. One file per log, named by its ID, so sending a log twice can't make two.
var FOLDER = 'folder';

function reason(e) {
  return ((e && (e.name || e.code)) || 'Error') + ': ' + ((e && e.message) || String(e));
}

async function folder() {
  var id = localStorage.getItem(FOLDER);
  if (!id) throw new Error('no folder picked yet');
  return Pebble.fileSystem.getHandle(id);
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
    respond({ ok: true, name: dir.name, files: names.sort(), today: today });
  } catch (e) {
    respond({ ok: false, error: reason(e) });
  }
});
