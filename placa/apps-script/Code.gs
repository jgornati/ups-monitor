// Recibe la temperatura de la placa, la guarda en la planilla y se la da a la app.
// No pegues este archivo directo: "sh apps-script/copiar.sh" lo copia con tu clave.

const KEY = 'PEGAR_CLAVE';
const SHEET_NAME = 'Datos';
const POINTS = 72; // 6 horas, a un dato cada 5 minutos

function doPost(e) {
  const data = JSON.parse(e.postData.contents);
  if (data.key !== KEY) return text_('clave incorrecta');
  if (typeof data.celsius !== 'number') return text_('dato invalido');
  sheet_().appendRow([new Date(), data.celsius, String(data.level)]);
  return text_('ok');
}

function doGet(e) {
  if (e.parameter.key !== KEY) return json_({ error: 'clave incorrecta' });
  const sheet = sheet_();
  const count = Math.min(sheet.getLastRow() - 1, POINTS);
  const rows = count > 0
    ? sheet.getRange(sheet.getLastRow() - count + 1, 1, count, 3).getValues()
    : [];
  return json_({
    points: rows.map(([time, celsius]) => [time.getTime(), celsius]),
    level: count > 0 ? rows[rows.length - 1][2] : null,
  });
}

function sheet_() {
  const file = SpreadsheetApp.getActiveSpreadsheet();
  const existing = file.getSheetByName(SHEET_NAME);
  if (existing) return existing;
  const sheet = file.insertSheet(SHEET_NAME);
  sheet.appendRow(['Fecha', 'Temperatura °C', 'Estado']);
  sheet.setFrozenRows(1);
  sheet.getRange('A2:A').setNumberFormat('dd/mm/yyyy hh:mm');
  return sheet;
}

function text_(message) {
  return ContentService.createTextOutput(message);
}

function json_(value) {
  return ContentService.createTextOutput(JSON.stringify(value))
    .setMimeType(ContentService.MimeType.JSON);
}
