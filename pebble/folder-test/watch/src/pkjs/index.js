// Passes messages between the watch and the plugin. The watch keeps a log until SavedId comes back.
var PLUGIN = '5d1f0c52-6a0e-4b7e-9a35-2f7c1f0b7e11';

function send(message) {
  Pebble.sendAppMessage(message, null, function () { console.log('watch did not get ' + JSON.stringify(message)); });
}

function invoke(action, args) {
  return Pebble.invokeAction({ plugin: PLUGIN, action: action, args: args }).then(function (result) {
    if (!result.ok) throw new Error(result.message || result.code || 'unknown');
    return result.text;
  });
}

function fail(e) {
  console.log('failed: ' + ((e && e.message) || e));
  send({ Error: String((e && e.code ? e.code + ' ' : '') + ((e && e.message) || e)).slice(0, 110) });
}

Pebble.addEventListener('ready', function () { send({ Ready: 1 }); });

Pebble.addEventListener('appmessage', function (event) {
  var p = event.payload;
  if (p.LogId !== undefined) {
    invoke('save_log', { id: p.LogId, time: p.LogTime, firmware: p.Firmware || '' })
      .then(function () { send({ SavedId: p.LogId, SavedTime: p.LogTime }); }).catch(fail);
  } else if (p.ReadToday !== undefined) {
    invoke('read_today', {}).then(function (text) { send({ Today: String(text).slice(0, 110) }); }).catch(fail);
  }
});
