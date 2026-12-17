import fs from 'node:fs';
import path from 'node:path';
import { createRequire } from 'node:module';

const require = createRequire(import.meta.url);
const app = require('../../web/app.js');

function printDouble(key, value) {
  // Print with high precision; numeric comparison (tol 1e-9) is authoritative.
  console.log(`${key}=${Number(value).toPrecision(17)}`);
}

function findById(records, id) {
  return records.find(c => c.idRute === id) || null;
}

function rankOf(ranking, id) {
  for (let i = 0; i < ranking.length; i++) {
    if (ranking[i].idRute === id) return i + 1;
  }
  return -1;
}

const csvPath = process.argv[2] || path.resolve('data/dataset_synthetic.csv');
const csvText = fs.readFileSync(csvPath, 'utf8');
const report = app.loadCsvText(csvText);
console.log(`LOAD_SUCCESS=${report.success ? 1 : 0}`);
console.log(`COUNT=${report.loadedCount}`);

const records = report.records;
const scoreResult = app.computeAllScores(records);
console.log(`SCORE_OK=${scoreResult.ok ? 1 : 0}`);

const ranking = app.buildRanking(records);
if (ranking.length > 0) {
  console.log(`RANK_TOP=${ranking[0].idRute}`);
  printDouble('RANK_TOP_S', ranking[0].s);
}
console.log(`RANK_R005=${rankOf(ranking, 'R005')}`);
console.log(`RANK_R023=${rankOf(ranking, 'R023')}`);

const r001 = findById(records, 'R001');
if (r001) {
  printDouble('R001.scoreJarak', r001.scoreJarak);
  printDouble('R001.scoreWaktu', r001.scoreWaktu);
  printDouble('R001.scoreKemacetan', r001.scoreKemacetan);
  printDouble('R001.M1', r001.m1);
  printDouble('R001.okupansiPersen', r001.okupansiPersen);
  printDouble('R001.scoreKapasitas', r001.scoreKapasitas);
  printDouble('R001.scoreOkupansi', r001.scoreOkupansi);
  printDouble('R001.scoreFrekuensi', r001.scoreFrekuensi);
  printDouble('R001.M2', r001.m2);
  printDouble('R001.S', r001.s);
}

const r010 = findById(records, 'R010');
if (r010) {
  printDouble('R010.scoreJarak', r010.scoreJarak);
  printDouble('R010.scoreWaktu', r010.scoreWaktu);
  printDouble('R010.scoreKemacetan', r010.scoreKemacetan);
  printDouble('R010.M1', r010.m1);
  printDouble('R010.okupansiPersen', r010.okupansiPersen);
  printDouble('R010.scoreKapasitas', r010.scoreKapasitas);
  printDouble('R010.scoreOkupansi', r010.scoreOkupansi);
  printDouble('R010.scoreFrekuensi', r010.scoreFrekuensi);
  printDouble('R010.M2', r010.m2);
  printDouble('R010.S', r010.s);
}

const sCendana = app.linearSearchByKeyword(records, 'cendana');
const sZzz = app.linearSearchByKeyword(records, 'zzz');
console.log(`SEARCH_cendana=${sCendana.length}`);
console.log(`SEARCH_zzz=${sZzz.length}`);

const invalidC = app.buildCandidate({
  idRute: 'RX1', namaRute: 'Rute Invalid', jarakKm: '0', waktuTempuhMenit: '10',
  tingkatKemacetan: '1', kapasitasPenumpang: '10', penumpangAktual: '5',
  frekuensiPerHari: '2', dataOrigin: 'SYNTHETIC', seed: '42'
});
console.log(`INVALID_STATUS=${invalidC.status}`);
console.log(`INVALID_REASON=${invalidC.alasanStatus}`);

const incompleteC = app.buildCandidate({
  idRute: 'RX1', namaRute: 'Rute Invalid', jarakKm: '', waktuTempuhMenit: '10',
  tingkatKemacetan: '1', kapasitasPenumpang: '10', penumpangAktual: '5',
  frekuensiPerHari: '2', dataOrigin: 'SYNTHETIC', seed: '42'
});
console.log(`INCOMPLETE_STATUS=${incompleteC.status}`);
console.log(`INCOMPLETE_REASON=${incompleteC.alasanStatus}`);
