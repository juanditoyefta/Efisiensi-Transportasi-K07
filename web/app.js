/* K07 Efisiensi Transportasi Publik - demo web statis.
   Logika mengikuti implementasi C++17 (src/candidate.cpp, m1.cpp, m2.cpp, scoring.cpp, ranking.cpp, search.cpp).
   Bukan pengganti C++17; GitHub Pages tidak menjalankan binary C++. */

const DEFAULT_CSV = `id_rute,nama_rute,jarak_km,waktu_tempuh_menit,tingkat_kemacetan,kapasitas_penumpang,penumpang_aktual,frekuensi_per_hari,data_origin,seed
R001,Koridor Cendana,10.4,46.0,4,58,64,13,SYNTHETIC,42
R002,Koridor Beringin,5.5,22.1,3,44,16,6,SYNTHETIC,42
R003,Koridor Melati,16.7,64.7,3,28,21,12,SYNTHETIC,42
R004,Koridor Kenanga,58.6,77.4,0,78,46,1,SYNTHETIC,42
R005,Koridor Anggrek,24.6,73.1,2,74,50,11,SYNTHETIC,42
R006,Koridor Bakung,7.1,29.9,3,27,29,14,SYNTHETIC,42
R007,Koridor Flamboyan,11.5,48.6,4,40,41,18,SYNTHETIC,42
R008,Koridor Akasia,9.0,38.8,4,30,19,8,SYNTHETIC,42
R009,Koridor Mahoni,10.2,34.5,2,15,11,11,SYNTHETIC,42
R010,Koridor Randu,78.6,113.2,2,87,61,2,SYNTHETIC,42
R011,Koridor Sawo,14.9,41.5,1,84,63,10,SYNTHETIC,42
R012,Koridor Nangka,4.9,23.7,3,30,38,16,SYNTHETIC,42
R013,Koridor Rambutan,6.4,38.5,4,53,58,13,SYNTHETIC,42
R014,Koridor Durian,5.0,20.5,2,45,26,10,SYNTHETIC,42
R015,Koridor Mangga,19.1,71.5,2,26,18,12,SYNTHETIC,42
R016,Koridor Jambu,37.9,45.3,1,82,58,2,SYNTHETIC,42
R017,Koridor Kedondong,18.4,62.5,2,81,60,11,SYNTHETIC,42
R018,Koridor Salak,8.4,43.5,2,33,35,17,SYNTHETIC,42
R019,Koridor Sirsak,5.6,22.5,3,57,68,20,SYNTHETIC,42
R020,Koridor Markisa,7.2,27.2,3,34,13,10,SYNTHETIC,42
R021,Koridor Kelapa,16.3,39.3,1,17,10,17,SYNTHETIC,42
R022,Koridor Pinang,71.2,81.3,0,76,57,1,SYNTHETIC,42
R023,Koridor Aren,24.6,73.1,2,74,50,11,SYNTHETIC,42
R024,Koridor Rotan,9.0,43.6,2,33,38,20,SYNTHETIC,42
R025,Koridor Bambu,6.2,22.4,3,46,53,18,SYNTHETIC,42
R026,Koridor Pandan,8.3,31.6,2,35,17,10,SYNTHETIC,42
R027,Koridor Serai,9.8,33.5,1,28,19,10,SYNTHETIC,42
R028,Koridor Kayu Manis,47.5,57.4,1,64,43,3,SYNTHETIC,42
R029,Koridor Pala,18.3,44.7,1,66,43,13,SYNTHETIC,42
R030,Koridor Cengkeh,5.6,22.0,3,35,38,21,SYNTHETIC,42`;

const CSV_HEADER = 'id_rute,nama_rute,jarak_km,waktu_tempuh_menit,tingkat_kemacetan,kapasitas_penumpang,penumpang_aktual,frekuensi_per_hari,data_origin,seed';
const CSV_COLUMNS = CSV_HEADER.split(',');
const REQUIRED_COLUMNS = 8;
const MAX_COLUMNS = 10;
const HISTORY_CAPACITY = 100;

function trimCopy(text) {
  return String(text ?? '').replace(/^\s+|\s+$/g, '');
}

function lowerCopy(text) {
  return trimCopy(text).toLowerCase();
}

function isMissingToken(token) {
  const value = lowerCopy(token);
  return value === '' || value === '-' || value === 'n/a' || value === 'na' ||
    value === 'null' || value === 'unknown' || value === '?';
}

function parseDoubleToken(token) {
  const value = trimCopy(token);
  if (isMissingToken(value)) return { state: 'missing' };
  if (!/^[+-]?(\d+(\.\d*)?|\.\d+)([eE][+-]?\d+)?$/.test(value)) return { state: 'malformed' };
  const parsed = Number(value);
  if (!Number.isFinite(parsed)) return { state: 'malformed' };
  return { state: 'ok', value: parsed };
}

function parseIntToken(token) {
  const value = trimCopy(token);
  if (isMissingToken(value)) return { state: 'missing' };
  if (!/^[+-]?\d+$/.test(value)) return { state: 'malformed' };
  const parsed = Number(value);
  if (!Number.isInteger(parsed) || parsed < -2147483648 || parsed > 2147483647) return { state: 'malformed' };
  return { state: 'ok', value: parsed };
}

function parseTextToken(token) {
  if (isMissingToken(token)) return { ok: false, value: '' };
  return { ok: true, value: trimCopy(token) };
}

function buildCandidate(raw) {
  const candidate = {
    idRute: '', namaRute: '', jarakKm: 0, waktuTempuhMenit: 0, tingkatKemacetan: 0,
    kapasitasPenumpang: 0, penumpangAktual: 0, frekuensiPerHari: 0,
    dataOrigin: 'SYNTHETIC', seed: 42,
    status: 'DATA_INCOMPLETE', alasanStatus: '',
    scoreJarak: 0, scoreWaktu: 0, scoreKemacetan: 0,
    okupansiPersen: 0, scoreKapasitas: 0, scoreOkupansi: 0, scoreFrekuensi: 0,
    m1: 0, m2: 0, s: 0
  };
  const missing = [];
  const malformed = [];

  const id = parseTextToken(raw.idRute);
  candidate.idRute = id.value;
  if (!id.ok) missing.push('id_rute');
  const nama = parseTextToken(raw.namaRute);
  candidate.namaRute = nama.value;
  if (!nama.ok) missing.push('nama_rute');

  function parseDoubleField(token, name, setter) {
    const r = parseDoubleToken(token);
    if (r.state === 'ok') setter(r.value);
    else if (r.state === 'missing') missing.push(name);
    else malformed.push(name);
  }
  function parseIntField(token, name, setter) {
    const r = parseIntToken(token);
    if (r.state === 'ok') setter(r.value);
    else if (r.state === 'missing') missing.push(name);
    else malformed.push(name);
  }

  parseDoubleField(raw.jarakKm, 'jarak_km', v => { candidate.jarakKm = v; });
  parseDoubleField(raw.waktuTempuhMenit, 'waktu_tempuh_menit', v => { candidate.waktuTempuhMenit = v; });
  parseIntField(raw.tingkatKemacetan, 'tingkat_kemacetan', v => { candidate.tingkatKemacetan = v; });
  parseIntField(raw.kapasitasPenumpang, 'kapasitas_penumpang', v => { candidate.kapasitasPenumpang = v; });
  parseIntField(raw.penumpangAktual, 'penumpang_aktual', v => { candidate.penumpangAktual = v; });
  parseIntField(raw.frekuensiPerHari, 'frekuensi_per_hari', v => { candidate.frekuensiPerHari = v; });

  const origin = parseTextToken(raw.dataOrigin);
  candidate.dataOrigin = origin.ok ? origin.value : 'SYNTHETIC';
  const seed = parseIntToken(raw.seed);
  candidate.seed = seed.state === 'ok' ? seed.value : 42;

  if (missing.length > 0 || malformed.length > 0) {
    let reason = 'DATA_INCOMPLETE';
    if (missing.length > 0) reason += '; field kosong/tidak diketahui: ' + missing.join(', ');
    if (malformed.length > 0) reason += '; field tidak dapat diparse: ' + malformed.join(', ');
    candidate.status = 'DATA_INCOMPLETE';
    candidate.alasanStatus = reason;
    return candidate;
  }

  const invalid = [];
  if (candidate.jarakKm <= 0) invalid.push('jarak_km harus > 0');
  if (candidate.waktuTempuhMenit <= 0) invalid.push('waktu_tempuh_menit harus > 0');
  if (candidate.tingkatKemacetan < 0 || candidate.tingkatKemacetan > 4) invalid.push('tingkat_kemacetan harus 0..4');
  if (candidate.kapasitasPenumpang <= 0) invalid.push('kapasitas_penumpang harus > 0');
  if (candidate.penumpangAktual < 0) invalid.push('penumpang_aktual harus >= 0');
  if (candidate.frekuensiPerHari <= 0) invalid.push('frekuensi_per_hari harus > 0');

  if (invalid.length > 0) {
    candidate.status = 'INVALID';
    candidate.alasanStatus = 'INVALID; ' + invalid.join(', ');
    return candidate;
  }

  candidate.status = 'VALID';
  candidate.alasanStatus = 'OK';
  return candidate;
}

function parseCsvLine(line) {
  const fields = [];
  let current = '';
  let inQuotes = false;
  let afterQuote = false;
  for (let i = 0; i < line.length; i++) {
    const ch = line[i];
    if (inQuotes) {
      if (ch === '"') {
        if (i + 1 < line.length && line[i + 1] === '"') { current += '"'; i++; }
        else { inQuotes = false; afterQuote = true; }
      } else if (ch !== '\r') {
        current += ch;
      }
      continue;
    }
    if (afterQuote) {
      if (ch === ',') { fields.push(current); current = ''; afterQuote = false; continue; }
      if (ch === '\r' || ch === ' ' || ch === '\t') continue;
      return { ok: false, error: 'ada karakter setelah kutip penutup' };
    }
    if (ch === ',') { fields.push(current); current = ''; }
    else if (ch === '"') {
      if (trimCopy(current) !== '') return { ok: false, error: 'kutip berada di tengah field' };
      current = ''; inQuotes = true;
    } else if (ch !== '\r') {
      current += ch;
    }
  }
  if (inQuotes) return { ok: false, error: 'kutip pembuka tidak ditutup' };
  fields.push(current);
  return { ok: true, fields };
}

function validateHeader(fields) {
  if (fields.length > 0 && fields[0].charCodeAt(0) === 0xFEFF) fields[0] = fields[0].slice(1);
  if (fields.length < REQUIRED_COLUMNS || fields.length > MAX_COLUMNS) {
    return { ok: false, error: 'jumlah kolom header ' + fields.length + ' (diharapkan 8 sampai 10)' };
  }
  for (let i = 0; i < fields.length; i++) {
    if (lowerCopy(fields[i]) !== CSV_COLUMNS[i]) {
      return { ok: false, error: 'kolom header ke-' + (i + 1) + ' tidak dikenali: ' + trimCopy(fields[i]) };
    }
  }
  return { ok: true };
}

function loadCsvText(text) {
  const report = { success: false, loadedCount: 0, dataLineCount: 0, issues: [], message: '', records: [] };
  const normalized = String(text).replace(/\r\n/g, '\n').replace(/\r/g, '\n');
  const lines = normalized.split('\n');
  if (lines.length > 0 && lines[lines.length - 1] === '') lines.pop();
  if (lines.length === 0) { report.message = 'File kosong.'; return report; }

  const headerParsed = parseCsvLine(lines[0]);
  if (!headerParsed.ok) { report.message = 'Header CSV rusak: ' + headerParsed.error; return report; }
  const headerCheck = validateHeader(headerParsed.fields);
  if (!headerCheck.ok) { report.message = 'Header CSV tidak valid: ' + headerCheck.error; return report; }

  const pending = [];
  for (let idx = 1; idx < lines.length; idx++) {
    const line = lines[idx];
    const lineNumber = idx + 1;
    if (trimCopy(line) === '') continue;
    report.dataLineCount++;

    const parsed = parseCsvLine(line);
    if (!parsed.ok) {
      report.issues.push({ lineNumber, status: 'DATA_INCOMPLETE', detail: 'CSV rusak: ' + parsed.error });
      continue;
    }
    const fields = parsed.fields;
    if (fields.length < REQUIRED_COLUMNS || fields.length > MAX_COLUMNS) {
      report.issues.push({ lineNumber, status: 'DATA_INCOMPLETE', detail: 'jumlah kolom ' + fields.length + ' (diharapkan 8 sampai 10)' });
      continue;
    }

    const raw = {
      idRute: fields[0], namaRute: fields[1], jarakKm: fields[2], waktuTempuhMenit: fields[3],
      tingkatKemacetan: fields[4], kapasitasPenumpang: fields[5], penumpangAktual: fields[6],
      frekuensiPerHari: fields[7], dataOrigin: fields.length > 8 ? fields[8] : '',
      seed: fields.length > 9 ? fields[9] : ''
    };
    const candidate = buildCandidate(raw);
    if (candidate.status !== 'VALID') {
      report.issues.push({ lineNumber, status: candidate.status, detail: candidate.alasanStatus });
      continue;
    }
    const dup = pending.find(c => lowerCopy(c.idRute) === lowerCopy(candidate.idRute));
    if (dup) {
      report.issues.push({ lineNumber, status: 'INVALID', detail: 'id_rute duplikat: ' + candidate.idRute });
      continue;
    }
    pending.push(candidate);
  }

  if (report.issues.length > 0) {
    report.message = 'Muat dibatalkan: ' + report.issues.length + ' baris bermasalah; data lama tidak diubah.';
    return report;
  }
  if (pending.length === 0) {
    report.message = 'File tidak berisi record valid; data lama tidak diubah.';
    return report;
  }
  report.success = true;
  report.records = pending;
  report.loadedCount = pending.length;
  report.message = 'Berhasil memuat ' + pending.length + ' record.';
  return report;
}

function escapeCsvField(value) {
  const s = String(value);
  if (!/[",\r\n]/.test(s)) return s;
  return '"' + s.replace(/"/g, '""') + '"';
}

function formatCsvRecord(c) {
  return [c.idRute, c.namaRute, c.jarakKm, c.waktuTempuhMenit, c.tingkatKemacetan,
    c.kapasitasPenumpang, c.penumpangAktual, c.frekuensiPerHari, c.dataOrigin, c.seed]
    .map(escapeCsvField).join(',');
}

function toCsv(records) {
  return CSV_HEADER + '\n' + records.map(formatCsvRecord).join('\n') + '\n';
}

function costScore(value, min, max) {
  if (!Number.isFinite(value) || !Number.isFinite(min) || !Number.isFinite(max)) return { ok: false };
  if (max < min) return { ok: false };
  if (max === min) return { ok: true, value: 50.0 };
  return { ok: true, value: 100.0 * (max - value) / (max - min) };
}

function benefitScore(value, min, max) {
  if (!Number.isFinite(value) || !Number.isFinite(min) || !Number.isFinite(max)) return { ok: false };
  if (max < min) return { ok: false };
  if (max === min) return { ok: true, value: 50.0 };
  return { ok: true, value: 100.0 * (value - min) / (max - min) };
}

function ordinalCostScore(level) {
  switch (level) {
    case 0: return { ok: true, value: 100.0 };
    case 1: return { ok: true, value: 75.0 };
    case 2: return { ok: true, value: 50.0 };
    case 3: return { ok: true, value: 25.0 };
    case 4: return { ok: true, value: 0.0 };
    default: return { ok: false };
  }
}

function occupancyPercent(penumpangAktual, kapasitas) {
  if (kapasitas <= 0 || penumpangAktual < 0) return { ok: false };
  const out = (penumpangAktual / kapasitas) * 100.0;
  if (!Number.isFinite(out)) return { ok: false };
  return { ok: true, value: out };
}

function occupancyScore(okupansiPersen) {
  if (!Number.isFinite(okupansiPersen)) return { ok: false };
  const selisih = Math.abs(okupansiPersen - 70.0);
  let score = 100.0 - selisih * 100.0 / 70.0;
  if (score < 0.0) score = 0.0;
  if (score > 100.0) score = 100.0;
  return { ok: true, value: score };
}

function computeM1(records) {
  let minJarak = Infinity, maxJarak = -Infinity, minWaktu = Infinity, maxWaktu = -Infinity;
  let validCount = 0;
  for (const c of records) {
    if (c.status !== 'VALID') continue;
    validCount++;
    if (c.jarakKm < minJarak) minJarak = c.jarakKm;
    if (c.jarakKm > maxJarak) maxJarak = c.jarakKm;
    if (c.waktuTempuhMenit < minWaktu) minWaktu = c.waktuTempuhMenit;
    if (c.waktuTempuhMenit > maxWaktu) maxWaktu = c.waktuTempuhMenit;
  }
  if (validCount === 0) return { ok: false, message: 'Tidak ada record VALID untuk menghitung M1.' };
  const zeroJarakRange = minJarak === maxJarak;
  const zeroWaktuRange = minWaktu === maxWaktu;
  for (const c of records) {
    if (c.status !== 'VALID') continue;
    const sj = costScore(c.jarakKm, minJarak, maxJarak);
    const sw = costScore(c.waktuTempuhMenit, minWaktu, maxWaktu);
    const sk = ordinalCostScore(c.tingkatKemacetan);
    if (!sj.ok) return { ok: false, message: 'Gagal menghitung skor jarak untuk ' + c.idRute };
    if (!sw.ok) return { ok: false, message: 'Gagal menghitung skor waktu untuk ' + c.idRute };
    if (!sk.ok) return { ok: false, message: 'Tingkat kemacetan tidak dikenal untuk ' + c.idRute };
    c.scoreJarak = sj.value;
    c.scoreWaktu = sw.value;
    c.scoreKemacetan = sk.value;
    c.m1 = 0.35 * sj.value + 0.40 * sw.value + 0.25 * sk.value;
  }
  let message = 'M1 dihitung untuk ' + validCount + ' record VALID; jarak [' +
    minJarak.toFixed(2) + ', ' + maxJarak.toFixed(2) + '], waktu [' +
    minWaktu.toFixed(2) + ', ' + maxWaktu.toFixed(2) + '].';
  if (zeroJarakRange) message += ' max==min pada jarak: skor jarak 50.';
  if (zeroWaktuRange) message += ' max==min pada waktu: skor waktu 50.';
  return { ok: true, message, validCount, minJarak, maxJarak, minWaktu, maxWaktu };
}

function computeM2(records) {
  let minKapasitas = Infinity, maxKapasitas = -Infinity, minFrekuensi = Infinity, maxFrekuensi = -Infinity;
  let validCount = 0;
  for (const c of records) {
    if (c.status !== 'VALID') continue;
    validCount++;
    const kapasitas = c.kapasitasPenumpang;
    const frekuensi = c.frekuensiPerHari;
    if (kapasitas < minKapasitas) minKapasitas = kapasitas;
    if (kapasitas > maxKapasitas) maxKapasitas = kapasitas;
    if (frekuensi < minFrekuensi) minFrekuensi = frekuensi;
    if (frekuensi > maxFrekuensi) maxFrekuensi = frekuensi;
  }
  if (validCount === 0) return { ok: false, message: 'Tidak ada record VALID untuk menghitung M2.' };
  const zeroKapasitasRange = minKapasitas === maxKapasitas;
  const zeroFrekuensiRange = minFrekuensi === maxFrekuensi;
  for (const c of records) {
    if (c.status !== 'VALID') continue;
    const skp = benefitScore(c.kapasitasPenumpang, minKapasitas, maxKapasitas);
    const op = occupancyPercent(c.penumpangAktual, c.kapasitasPenumpang);
    const so = op.ok ? occupancyScore(op.value) : { ok: false };
    const sf = benefitScore(c.frekuensiPerHari, minFrekuensi, maxFrekuensi);
    if (!skp.ok) return { ok: false, message: 'Gagal menghitung skor kapasitas untuk ' + c.idRute };
    if (!op.ok) return { ok: false, message: 'Gagal menghitung okupansi untuk ' + c.idRute + ': kapasitas harus > 0' };
    if (!so.ok) return { ok: false, message: 'Gagal menghitung skor okupansi untuk ' + c.idRute };
    if (!sf.ok) return { ok: false, message: 'Gagal menghitung skor frekuensi untuk ' + c.idRute };
    c.okupansiPersen = op.value;
    c.scoreKapasitas = skp.value;
    c.scoreOkupansi = so.value;
    c.scoreFrekuensi = sf.value;
    c.m2 = 0.50 * skp.value + 0.30 * so.value + 0.20 * sf.value;
  }
  let message = 'M2 dihitung untuk ' + validCount + ' record VALID; kapasitas [' +
    minKapasitas.toFixed(2) + ', ' + maxKapasitas.toFixed(2) + '], frekuensi [' +
    minFrekuensi.toFixed(2) + ', ' + maxFrekuensi.toFixed(2) + ']; target okupansi 70%.';
  if (zeroKapasitasRange) message += ' max==min pada kapasitas: skor kapasitas 50.';
  if (zeroFrekuensiRange) message += ' max==min pada frekuensi: skor frekuensi 50.';
  return { ok: true, message, validCount, minKapasitas, maxKapasitas, minFrekuensi, maxFrekuensi };
}

function computeAllScores(records) {
  const m1 = computeM1(records);
  if (!m1.ok) return { ok: false, message: m1.message };
  const m2 = computeM2(records);
  if (!m2.ok) return { ok: false, message: m2.message };
  let validCount = 0;
  for (const c of records) {
    if (c.status !== 'VALID') {
      c.m1 = 0; c.m2 = 0; c.s = 0;
      continue;
    }
    c.s = 0.50 * c.m1 + 0.50 * c.m2;
    validCount++;
  }
  return {
    ok: true,
    message: m1.message + ' ' + m2.message + ' S = 0.50*M1 + 0.50*M2 dihitung untuk ' + validCount + ' record VALID.',
    validCount,
    m1, m2
  };
}

function rankingPrecedes(left, right) {
  if (left.s !== right.s) return left.s > right.s;
  if (left.m1 !== right.m1) return left.m1 > right.m1;
  if (left.m2 !== right.m2) return left.m2 > right.m2;
  return left.idRute < right.idRute;
}

function selectionSortRanking(refs) {
  const n = refs.length;
  for (let i = 0; i + 1 < n; i++) {
    let best = i;
    for (let j = i + 1; j < n; j++) {
      if (rankingPrecedes(refs[j], refs[best])) best = j;
    }
    if (best !== i) {
      const tmp = refs[i];
      refs[i] = refs[best];
      refs[best] = tmp;
    }
  }
  return refs;
}

function buildRanking(records) {
  const refs = [];
  for (const c of records) {
    if (c.status === 'VALID') refs.push(c);
  }
  selectionSortRanking(refs);
  return refs;
}

function equalsIgnoreCase(left, right) {
  return lowerCopy(left) === lowerCopy(right);
}

function containsIgnoreCase(haystack, needle) {
  const h = String(haystack).toLowerCase();
  const n = String(needle).toLowerCase();
  if (n === '') return true;
  return h.indexOf(n) !== -1;
}

function linearSearchByKeyword(records, keyword) {
  const results = [];
  for (const c of records) {
    if (equalsIgnoreCase(c.idRute, keyword) || containsIgnoreCase(c.namaRute, keyword)) {
      results.push(c);
    }
  }
  return results;
}

function fmt2(value) {
  return Number(value).toFixed(2);
}

function fmtNum(value) {
  if (!Number.isFinite(value)) return String(value);
  if (Number.isInteger(value)) return String(value);
  return String(value);
}

function statusBadge(status) {
  const cls = status === 'VALID' ? 'valid' : status === 'DATA_INCOMPLETE' ? 'incomplete' : 'invalid';
  return '<span class="badge ' + cls + '">' + escapeHtml(status) + '</span>';
}

function escapeHtml(value) {
  return String(value)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
    .replace(/'/g, '&#39;');
}

const state = {
  records: [],
  history: [],
  editingId: null,
  lastSearch: ''
};

function snapshot() {
  return JSON.parse(JSON.stringify(state.records));
}

function pushHistory(kind, detail) {
  state.history.push({ kind, detail, before: snapshot() });
  if (state.history.length > HISTORY_CAPACITY) {
    state.history.shift();
  }
}

function popHistory() {
  return state.history.pop();
}

function setNotice(el, message, kind) {
  el.className = 'notice ' + (kind || '');
  el.textContent = message;
  el.classList.remove('hidden');
}

function hideNotice(el) {
  el.classList.add('hidden');
  el.textContent = '';
}

function showNoticeList(el, title, items, kind) {
  const lines = items.slice(0, 8).map(i => '<li>' + escapeHtml(i) + '</li>').join('');
  const extra = items.length > 8 ? '<li>... dan ' + (items.length - 8) + ' item lainnya.</li>' : '';
  el.className = 'notice ' + (kind || '');
  el.innerHTML = '<strong>' + escapeHtml(title) + '</strong><ul>' + lines + extra + '</ul>';
  el.classList.remove('hidden');
}

function renderSummary(ranking, scoreResult) {
  const total = state.records.length;
  const valid = state.records.filter(r => r.status === 'VALID').length;
  const incomplete = state.records.filter(r => r.status === 'DATA_INCOMPLETE').length;
  const invalid = state.records.filter(r => r.status === 'INVALID').length;
  document.getElementById('statTotal').textContent = String(total);
  document.getElementById('statValid').textContent = String(valid);
  document.getElementById('statIncomplete').textContent = String(incomplete);
  document.getElementById('statInvalid').textContent = String(invalid);
  document.getElementById('statTop').textContent = ranking.length > 0 ? ranking[0].idRute : '—';
  if (scoreResult.ok && ranking.length > 0) {
    let sum = 0;
    for (const c of ranking) sum += c.s;
    document.getElementById('statAverage').textContent = fmt2(sum / ranking.length);
  } else {
    document.getElementById('statAverage').textContent = '—';
  }
}

function renderDataTable() {
  const filter = lowerCopy(document.getElementById('dataFilter').value);
  const tbody = document.getElementById('dataBody');
  const rows = [];
  let shown = 0;
  for (const c of state.records) {
    const hay = lowerCopy(c.idRute + ' ' + c.namaRute + ' ' + c.status);
    if (filter && hay.indexOf(filter) === -1) continue;
    shown++;
    rows.push('<tr>' +
      '<td>' + escapeHtml(c.idRute) + '</td>' +
      '<td>' + escapeHtml(c.namaRute) + '</td>' +
      '<td class="num">' + escapeHtml(fmtNum(c.jarakKm)) + '</td>' +
      '<td class="num">' + escapeHtml(fmtNum(c.waktuTempuhMenit)) + '</td>' +
      '<td class="num">' + escapeHtml(String(c.tingkatKemacetan)) + '</td>' +
      '<td class="num">' + escapeHtml(String(c.kapasitasPenumpang)) + '</td>' +
      '<td class="num">' + escapeHtml(String(c.penumpangAktual)) + '</td>' +
      '<td class="num">' + escapeHtml(String(c.frekuensiPerHari)) + '</td>' +
      '<td>' + statusBadge(c.status) + '<div class="small">' + escapeHtml(c.alasanStatus) + '</div></td>' +
      '<td><div class="row-actions">' +
      '<button class="mini" type="button" data-edit="' + escapeHtml(c.idRute) + '">Ubah</button>' +
      '<button class="mini" type="button" data-delete="' + escapeHtml(c.idRute) + '">Hapus</button>' +
      '</div></td></tr>');
  }
  tbody.innerHTML = rows.join('') || '<tr><td colspan="10">Tidak ada data yang cocok dengan filter.</td></tr>';
  document.getElementById('dataCount').textContent = shown + ' / ' + state.records.length + ' record';
}

function renderRanking(scoreResult) {
  const tbody = document.getElementById('rankingBody');
  const meta = document.getElementById('scoreMeta');
  const excluded = document.getElementById('excludedBox');
  if (!scoreResult.ok) {
    setNotice(meta, scoreResult.message, 'warn');
    tbody.innerHTML = '<tr><td colspan="13">Ranking belum tersedia karena tidak ada record VALID.</td></tr>';
  } else {
    setNotice(meta, scoreResult.message, '');
    const ranking = buildRanking(state.records);
    tbody.innerHTML = ranking.map((c, i) => '<tr>' +
      '<td class="num"><span class="badge rank">#' + (i + 1) + '</span></td>' +
      '<td>' + escapeHtml(c.idRute) + '</td>' +
      '<td>' + escapeHtml(c.namaRute) + '</td>' +
      '<td class="num">' + fmt2(c.scoreJarak) + '</td>' +
      '<td class="num">' + fmt2(c.scoreWaktu) + '</td>' +
      '<td class="num">' + fmt2(c.scoreKemacetan) + '</td>' +
      '<td class="num"><strong>' + fmt2(c.m1) + '</strong></td>' +
      '<td class="num">' + fmt2(c.okupansiPersen) + '</td>' +
      '<td class="num">' + fmt2(c.scoreKapasitas) + '</td>' +
      '<td class="num">' + fmt2(c.scoreOkupansi) + '</td>' +
      '<td class="num">' + fmt2(c.scoreFrekuensi) + '</td>' +
      '<td class="num"><strong>' + fmt2(c.m2) + '</strong></td>' +
      '<td class="num"><strong>' + fmt2(c.s) + '</strong></td></tr>'
    ).join('') || '<tr><td colspan="13">Tidak ada record VALID untuk diranking.</td></tr>';
  }

  const nonValid = state.records.filter(c => c.status !== 'VALID');
  if (nonValid.length === 0) {
    excluded.innerHTML = '<span class="muted">Record dikecualikan: (tidak ada DATA_INCOMPLETE/INVALID)</span>';
  } else {
    const items = nonValid.map(c =>
      '<li><strong>' + escapeHtml(c.idRute || '(tanpa id)') + '</strong> | ' + escapeHtml(c.status) +
      ' | ' + escapeHtml(c.alasanStatus) + ' | tidak dihitung dan tidak diranking</li>').join('');
    excluded.innerHTML = '<strong>Record dikecualikan (' + nonValid.length + '):</strong><ul>' + items + '</ul>';
  }
}

function renderHistory() {
  const box = document.getElementById('historyBox');
  if (state.history.length === 0) {
    box.innerHTML = '<p class="history-empty">Riwayat kosong.</p>';
    return;
  }
  const items = [];
  for (let i = state.history.length - 1; i >= 0; i--) {
    const h = state.history[i];
    const top = i === state.history.length - 1;
    items.push('<div class="history-item' + (top ? ' top' : '') + '">' +
      '<span class="tag">' + (top ? 'TOP' : ('#' + (i + 1))) + '</span>' +
      '<strong>' + escapeHtml(h.kind) + '</strong>' +
      '<span>' + escapeHtml(h.detail) + '</span>' +
      '<span class="muted">(' + h.before.length + ' record snapshot)</span></div>');
  }
  box.innerHTML = items.join('');
}

function renderSearch() {
  const tbody = document.getElementById('searchBody');
  const message = document.getElementById('searchMessage');
  const keyword = state.lastSearch;
  if (!keyword) {
    hideNotice(message);
    tbody.innerHTML = '<tr><td colspan="6" class="muted">Masukkan kata kunci untuk memulai pencarian.</td></tr>';
    return;
  }
  const results = linearSearchByKeyword(state.records, keyword);
  if (results.length === 0) {
    setNotice(message, 'Tidak ada rute yang cocok dengan kata kunci: ' + keyword, 'warn');
  } else {
    setNotice(message, 'Ditemukan ' + results.length + ' rute untuk kata kunci: ' + keyword, '');
  }
  tbody.innerHTML = results.map(c => '<tr>' +
    '<td>' + escapeHtml(c.idRute) + '</td>' +
    '<td>' + escapeHtml(c.namaRute) + '</td>' +
    '<td class="num">' + escapeHtml(fmtNum(c.jarakKm)) + '</td>' +
    '<td class="num">' + escapeHtml(fmtNum(c.waktuTempuhMenit)) + '</td>' +
    '<td class="num">' + escapeHtml(String(c.tingkatKemacetan)) + '</td>' +
    '<td>' + statusBadge(c.status) + '</td></tr>'
  ).join('') || '<tr><td colspan="6">Tidak ada hasil.</td></tr>';
}

function renderAll() {
  const scoreResult = computeAllScores(state.records);
  const ranking = scoreResult.ok ? buildRanking(state.records) : [];
  renderSummary(ranking, scoreResult);
  renderDataTable();
  renderRanking(scoreResult);
  renderHistory();
  renderSearch();
}

function readFormRaw() {
  const form = document.getElementById('recordForm');
  const data = new FormData(form);
  return {
    idRute: String(data.get('id_rute') || ''),
    namaRute: String(data.get('nama_rute') || ''),
    jarakKm: String(data.get('jarak_km') || ''),
    waktuTempuhMenit: String(data.get('waktu_tempuh_menit') || ''),
    tingkatKemacetan: String(data.get('tingkat_kemacetan') || ''),
    kapasitasPenumpang: String(data.get('kapasitas_penumpang') || ''),
    penumpangAktual: String(data.get('penumpang_aktual') || ''),
    frekuensiPerHari: String(data.get('frekuensi_per_hari') || ''),
    dataOrigin: 'SYNTHETIC',
    seed: '42'
  };
}

function fillForm(record) {
  const form = document.getElementById('recordForm');
  form.elements['id_rute'].value = record.idRute;
  form.elements['nama_rute'].value = record.namaRute;
  form.elements['jarak_km'].value = record.jarakKm;
  form.elements['waktu_tempuh_menit'].value = record.waktuTempuhMenit;
  form.elements['tingkat_kemacetan'].value = record.tingkatKemacetan;
  form.elements['kapasitas_penumpang'].value = record.kapasitasPenumpang;
  form.elements['penumpang_aktual'].value = record.penumpangAktual;
  form.elements['frekuensi_per_hari'].value = record.frekuensiPerHari;
}

function clearForm() {
  document.getElementById('recordForm').reset();
  state.editingId = null;
  document.getElementById('submitButton').textContent = 'Tambah rute';
  document.getElementById('cancelEditButton').classList.add('hidden');
}

function setEditMode(id) {
  const record = state.records.find(c => equalsIgnoreCase(c.idRute, id));
  if (!record) return;
  fillForm(record);
  state.editingId = record.idRute;
  document.getElementById('submitButton').textContent = 'Simpan perubahan';
  document.getElementById('cancelEditButton').classList.remove('hidden');
  document.getElementById('validasi').scrollIntoView({ behavior: 'smooth', block: 'start' });
}

function addRecord() {
  const candidate = buildCandidate(readFormRaw());
  const feedback = document.getElementById('formFeedback');
  if (candidate.status !== 'VALID') {
    setNotice(feedback, 'Ditolak: ' + candidate.status + ' - ' + candidate.alasanStatus, candidate.status === 'INVALID' ? 'error' : 'warn');
    renderAll();
    return;
  }
  const duplicate = state.records.find(c => equalsIgnoreCase(c.idRute, candidate.idRute));
  if (duplicate) {
    setNotice(feedback, 'Ditolak: id_rute duplikat ' + candidate.idRute, 'error');
    return;
  }
  pushHistory('TAMBAH', candidate.idRute);
  state.records.push(candidate);
  setNotice(feedback, 'Rute ditambahkan: ' + candidate.idRute + '. Jumlah record: ' + state.records.length + '.', '');
  clearForm();
  renderAll();
}

function updateRecord() {
  const candidate = buildCandidate(readFormRaw());
  const feedback = document.getElementById('formFeedback');
  if (candidate.status !== 'VALID') {
    setNotice(feedback, 'Ditolak: ' + candidate.status + ' - ' + candidate.alasanStatus, candidate.status === 'INVALID' ? 'error' : 'warn');
    renderAll();
    return;
  }
  const index = state.records.findIndex(c => equalsIgnoreCase(c.idRute, state.editingId));
  if (index === -1) {
    setNotice(feedback, 'ID tidak ditemukan: ' + state.editingId, 'error');
    return;
  }
  const duplicate = state.records.find((c, i) => i !== index && equalsIgnoreCase(c.idRute, candidate.idRute));
  if (duplicate) {
    setNotice(feedback, 'Ditolak: id_rute baru duplikat ' + candidate.idRute, 'error');
    return;
  }
  pushHistory('UBAH', state.editingId + ' -> ' + candidate.idRute);
  state.records[index] = candidate;
  setNotice(feedback, 'Rute diperbarui: ' + candidate.idRute + '.', '');
  clearForm();
  renderAll();
}

function deleteRecord(id) {
  const index = state.records.findIndex(c => equalsIgnoreCase(c.idRute, id));
  const feedback = document.getElementById('formFeedback');
  if (index === -1) {
    setNotice(feedback, 'ID tidak ditemukan: ' + id, 'error');
    return;
  }
  pushHistory('HAPUS', state.records[index].idRute);
  state.records.splice(index, 1);
  if (state.editingId && equalsIgnoreCase(state.editingId, id)) clearForm();
  setNotice(feedback, 'Rute dihapus: ' + id + '. Jumlah record: ' + state.records.length + '.', '');
  renderAll();
}

function validateOnly() {
  const candidate = buildCandidate(readFormRaw());
  const feedback = document.getElementById('formFeedback');
  const kind = candidate.status === 'VALID' ? '' : candidate.status === 'INVALID' ? 'error' : 'warn';
  setNotice(feedback, 'Hasil validasi: ' + candidate.status + ' - ' + candidate.alasanStatus, kind);
}

function undoLast() {
  const feedback = document.getElementById('formFeedback');
  const record = popHistory();
  if (!record) {
    setNotice(feedback, 'Riwayat kosong; tidak ada aksi yang dapat di-undo.', 'warn');
    return;
  }
  state.records = record.before;
  clearForm();
  setNotice(feedback, 'Undo berhasil: ' + record.kind + ' (' + record.detail + ').', '');
  renderAll();
}

function loadDefault() {
  const report = loadCsvText(DEFAULT_CSV);
  const feedback = document.getElementById('loadReport');
  if (!report.success) {
    setNotice(feedback, report.message, 'error');
    return;
  }
  pushHistory('MUAT', 'dataset default (' + report.loadedCount + ' record)');
  state.records = report.records;
  clearForm();
  setNotice(feedback, report.message + ' (seed 42, SYNTHETIC).', '');
  renderAll();
}

function exportCsv() {
  if (state.records.length === 0) {
    setNotice(document.getElementById('loadReport'), 'List kosong; simpan dibatalkan.', 'error');
    return;
  }
  const nonValid = state.records.find(c => c.status !== 'VALID');
  if (nonValid) {
    setNotice(document.getElementById('loadReport'), 'Simpan dibatalkan: record ' + nonValid.idRute + ' berstatus ' + nonValid.status + '.', 'error');
    return;
  }
  const blob = new Blob([toCsv(state.records)], { type: 'text/csv;charset=utf-8' });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a');
  a.href = url;
  a.download = 'dataset_k07.csv';
  document.body.appendChild(a);
  a.click();
  document.body.removeChild(a);
  URL.revokeObjectURL(url);
  setNotice(document.getElementById('loadReport'), 'Berhasil menyiapkan unduhan ' + state.records.length + ' record.', '');
}

function bindEvents() {
  document.getElementById('recordForm').addEventListener('submit', function (e) {
    e.preventDefault();
    if (state.editingId) updateRecord();
    else addRecord();
  });
  document.getElementById('validateButton').addEventListener('click', validateOnly);
  document.getElementById('cancelEditButton').addEventListener('click', function () {
    clearForm();
    hideNotice(document.getElementById('formFeedback'));
  });
  document.getElementById('refreshButton').addEventListener('click', renderAll);
  document.getElementById('resetButton').addEventListener('click', loadDefault);
  document.getElementById('exportButton').addEventListener('click', exportCsv);
  document.getElementById('undoButton').addEventListener('click', undoLast);
  document.getElementById('dataFilter').addEventListener('input', renderDataTable);
  document.getElementById('searchForm').addEventListener('submit', function (e) {
    e.preventDefault();
    state.lastSearch = trimCopy(document.getElementById('searchInput').value);
    renderSearch();
  });
  document.getElementById('csvFile').addEventListener('change', async function (e) {
    const file = e.target.files && e.target.files[0];
    if (!file) return;
    const text = await file.text();
    const report = loadCsvText(text);
    const feedback = document.getElementById('loadReport');
    if (!report.success) {
      const items = report.issues.map(i => 'baris ' + i.lineNumber + ': ' + i.status + ' - ' + i.detail);
      if (items.length > 0) showNoticeList(feedback, report.message, items, 'error');
      else setNotice(feedback, report.message, 'error');
      e.target.value = '';
      return;
    }
    pushHistory('MUAT', file.name + ' (' + report.loadedCount + ' record)');
    state.records = report.records;
    clearForm();
    setNotice(feedback, report.message, '');
    e.target.value = '';
    renderAll();
  });
  document.getElementById('dataBody').addEventListener('click', function (e) {
    const edit = e.target.closest('[data-edit]');
    if (edit) { setEditMode(edit.getAttribute('data-edit')); return; }
    const del = e.target.closest('[data-delete]');
    if (del) { deleteRecord(del.getAttribute('data-delete')); }
  });
  document.querySelectorAll('[data-preset]').forEach(function (btn) {
    btn.addEventListener('click', function () {
      const preset = btn.getAttribute('data-preset');
      if (preset === 'invalid') {
        fillForm({ idRute: 'R031', namaRute: 'Koridor Contoh Invalid', jarakKm: -1, waktuTempuhMenit: 20, tingkatKemacetan: 2, kapasitasPenumpang: 40, penumpangAktual: 20, frekuensiPerHari: 10 });
      } else {
        fillForm({ idRute: 'R032', namaRute: 'Koridor Contoh Incomplete', jarakKm: '', waktuTempuhMenit: 20, tingkatKemacetan: 2, kapasitasPenumpang: 40, penumpangAktual: 20, frekuensiPerHari: 10 });
      }
      validateOnly();
    });
  });
}

function init() {
  bindEvents();
  const report = loadCsvText(DEFAULT_CSV);
  if (report.success) {
    state.records = report.records;
  } else {
    setNotice(document.getElementById('loadReport'), 'Gagal memuat dataset default: ' + report.message, 'error');
  }
  renderAll();
}

if (typeof document !== 'undefined') {
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', init);
  else init();
}

if (typeof module !== 'undefined' && module.exports) {
  module.exports = {
    DEFAULT_CSV, buildCandidate, loadCsvText, computeM1, computeM2, computeAllScores,
    buildRanking, linearSearchByKeyword, costScore, benefitScore, ordinalCostScore,
    occupancyPercent, occupancyScore, selectionSortRanking, rankingPrecedes
  };
}
