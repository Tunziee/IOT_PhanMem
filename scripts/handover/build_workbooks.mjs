// Build the two Prompt 14 workbooks from verified per-test evidence and a blank bug template.
import fs from 'node:fs/promises';
import { pathToFileURL } from 'node:url';

const root = new URL('../../', import.meta.url).pathname.replace(/^\/(?=[A-Za-z]:)/, '');
const runtime = process.env.SNAPDOOR_ARTIFACT_TOOL_ENTRY;
if (!runtime) throw new Error('Set SNAPDOOR_ARTIFACT_TOOL_ENTRY to an installed artifact-tool entry module');
const { Workbook, SpreadsheetFile, FileBlob } = await import(pathToFileURL(runtime).href);
const data = JSON.parse(await fs.readFile(root + '/artifacts/handover/prompt14/test_dataset.json', 'utf8'));
const outDir = root + '/docs/testing/qc/final';
await fs.mkdir(outDir, { recursive: true });

const headers = ['TC-ID', 'Title', 'Precondition', 'Steps', 'Expected Result', 'Actual', 'Status'];
const suites = ['Native Test', 'Mock Server', 'Cloud Adapter', 'SyncManager', 'Remote Control', 'Independent QC'];
const wb = Workbook.create();
const summary = wb.worksheets.add('Summary');
for (const name of [...suites, 'Acceptance Test', 'Traceability', 'Defect Summary']) wb.worksheets.add(name);
const navy = '#183153';
const blue = '#DDECF8';
const font = 'Arial';

function styleSheet(ws, lastRow, widthD = 65) {
  ws.showGridLines = false;
  ws.getRange(`A1:G${lastRow}`).format.font = { name: font, size: 10 };
  ws.getRange('A1:G1').format = { fill: navy, font: { name: font, size: 10, bold: true, color: '#FFFFFF' } };
  ws.getRange(`A1:A${lastRow}`).format.columnWidth = 25;
  ws.getRange(`B1:B${lastRow}`).format.columnWidth = 40;
  ws.getRange(`C1:C${lastRow}`).format.columnWidth = 62;
  ws.getRange(`D1:D${lastRow}`).format.columnWidth = widthD;
  ws.getRange(`E1:E${lastRow}`).format.columnWidth = 85;
  ws.getRange(`F1:F${lastRow}`).format.columnWidth = 65;
  ws.getRange(`G1:G${lastRow}`).format.columnWidth = 18;
  ws.freezePanes.freezeRows(1);
  ws.getRange(`A1:G${lastRow}`).format.verticalAlignment = 'center';
}

for (const name of suites) {
  const ws = wb.worksheets.getItem(name);
  const rows = data.suites[name].rows;
  ws.getRange('A1:G1').values = [headers];
  ws.getRangeByIndexes(1, 0, rows.length, 7).values = rows.map(r => headers.map(h => r[h] ?? ''));
  styleSheet(ws, rows.length + 1);
}

{
  const ws = wb.worksheets.getItem('Acceptance Test');
  ws.getRange('A1:G1').values = [headers];
  ws.getRangeByIndexes(1, 0, data.acceptance.length, 7).values = data.acceptance.map(r => headers.map(h => r[h] ?? ''));
  styleSheet(ws, data.acceptance.length + 1);
}

{
  const ws = wb.worksheets.getItem('Traceability');
  ws.getRange('A1:E1').values = [['Requirement', 'Source / Function', 'TC liên quan', 'Bằng chứng thành phần', 'Còn thiếu để nghiệm thu']];
  ws.getRangeByIndexes(1, 0, data.traceability.length, 5).values = data.traceability.map(r => [...r, ...Array(5-r.length).fill('')].slice(0, 5));
  styleSheet(ws, data.traceability.length + 1);
}

{
  const ws = wb.worksheets.getItem('Defect Summary');
  ws.getRange('A1:F1').values = [['Defect ID', 'Title', 'Severity', 'Priority', 'State', 'Verification / limitation']];
  ws.getRangeByIndexes(1, 0, 3, 6).values = data.defects;
  styleSheet(ws, 4);
}

summary.showGridLines = false;
summary.getRange('A1:E1').values = [['Bộ kiểm thử', 'Số bài', 'PASS', 'FAIL', 'UNVERIFIED / NOT RUN']];
summary.getRange('A1:E1').format = { fill: navy, font: { name: font, size: 10, bold: true, color: '#FFFFFF' } };
summary.getRange('A2:A8').values = [...suites, 'Acceptance Test'].map(x => [x]);
for (let i = 0; i < 7; i++) {
  const name = [...suites, 'Acceptance Test'][i];
  const n = i < 6 ? data.suites[name].rows.length : data.acceptance.length;
  const row = i + 2;
  summary.getRange(`B${row}`).formulas = [[`=COUNTA('${name}'!A2:A${n + 1})`]];
  summary.getRange(`C${row}`).formulas = [[`=COUNTIF('${name}'!G2:G${n + 1},"PASS")`]];
  summary.getRange(`D${row}`).formulas = [[`=COUNTIF('${name}'!G2:G${n + 1},"FAIL")`]];
  summary.getRange(`E${row}`).formulas = [[`=B${row}-C${row}-D${row}`]];
}
summary.getRange('A9').values = [['Software tests (không gồm nghiệm thu)']];
for (const col of ['B','C','D','E']) summary.getRange(`${col}9`).formulas = [[`=SUM(${col}2:${col}7)`]];
summary.getRange('A10').values = [['Acceptance test (riêng, không cộng vào 195)']];
for (const col of ['B','C','D','E']) summary.getRange(`${col}10`).formulas = [[`=${col}8`]];
summary.getRange('A12').values = [['Mức bằng chứng']];
summary.getRange('B12').values = [['BUILD/NATIVE/MOCK trên máy phát triển; chưa HW/CLOUD/APP']];
summary.getRange('A13').values = [['Snapshot HEAD']];
summary.getRange('B13').values = [[data.source_head]];
summary.getRange('A14').values = [['Lưu ý QC']];
summary.getRange('B14').values = [['QC harness 19 bài chạy hồi quy; DIAG mới chưa QC độc lập trên board.']];
summary.getRange('A1:A14').format.columnWidth = 47;
summary.getRange('B1:B14').format.columnWidth = 75;
summary.getRange('C1:E14').format.columnWidth = 19;
summary.getRange('A9:E10').format.fill = blue;
summary.getRange('A9:E10').format.font = { name: font, size: 10, bold: true };
summary.freezePanes.freezeRows(1);

wb.recalculate();
const testOut = outDir + '/SnapDoor_IoT_Software_Test_Results.xlsx';
await (await SpreadsheetFile.exportXlsx(wb)).save(testOut);
console.log('TEST_WORKBOOK', testOut);

// The user supplied a blank 7-column bug report template; retain its layout.
const template = process.env.SNAPDOOR_BUG_TEMPLATE;
if (!template) throw new Error('Set SNAPDOOR_BUG_TEMPLATE to the supplied blank bug report workbook');
const bugWb = await SpreadsheetFile.importXlsx(await FileBlob.load(template));
const bug = bugWb.worksheets.getItemAt(0);
bug.getRange('A1').values = [['BUG REPORT - SNAPDOOR IOT - SOFTWARE HANDOVER']];
const defects = [
  ['P09-DEF-01',
   'Pending ACK Recovery\nModule: PendingStore, SDStorage, SyncManager\nPriority: P2\nRoot cause: ghi trực tiếp marker .ack, marker dở chặn retry.\nFix: .ack.tmp, verify/rename/readback; quarantine fail closed.\nBefore: artifacts/test_logs/def01_before_prompt11.log (test tái hiện lỗi).\nAfter: artifacts/test_logs/def01_storage_final_prompt11.log; def01_sync_final_prompt11.log.\nQC: artifacts/handover/prompt14/qc_faults.log.\nGiới hạn: SD/FAT, power loss, Cloud thật chưa kiểm.',
   'Precondition: Pending hợp lệ; Cloud ACK đúng event_id; fake FS tạo .ack dở.\nSteps: lưu Pending; inject partial .ack; retry ACK cùng ID; kiểm marker/payload.\nExpected: không tin marker hỏng; có thể phục hồi local ACK; không mất JPEG/JSON/ready.\nActual trước sửa: marker hỏng chặn local ACK. Sau sửa: hồi quy Native/QC PASS; xem log Prompt 14.',
   'Medium', 'RESOLVED', '', ''],
  ['P09-DEF-02',
   'Expired Command Execution\nModule: RemoteControl, NetworkRuntime, EventRuntime, CaptureWorker\nPriority: P2\nRoot cause: chỉ kiểm expiry khi nhận, không mang deadline qua queue.\nFix: guard UTC/monotonic và quyền ngay trước side effect.\nBefore: artifacts/test_logs/def02_before_prompt11.log; source review.\nAfter: artifacts/test_logs/def02_remote_final_prompt11.log; def02_pipeline_after_prompt11.log.\nQC: artifacts/handover/prompt14/qc_faults.log.\nGiới hạn: GPIO/camera/FreeRTOS thật chưa kiểm.',
   'Precondition: command hợp lệ nhận sát expires_at, queue giữ qua deadline.\nSteps: accept command; trì hoãn consumer; xử lý sau deadline; kiểm driver/handoff.\nExpected: reject trước side effect; outcome bền trước ACK.\nActual trước sửa: source path cho phép thực thi trễ (không đo GPIO). Sau sửa: fake clock/side-effect Native và QC PASS.',
   'Medium', 'RESOLVED', '', ''],
  ['QC-DOC-01',
   'Outdated Workspace Path\nModule: Documentation\nPriority: P3\nAGENTS.md và D-015 xác nhận C:\\Du_lieu\\IOT\\DoAn_IoT\\DoAn_IoT; CLAUDE.md còn D:\\DoAn_IoT.\nFix còn chờ quyền sửa CLAUDE.md; không sửa trong Prompt 14.\nGiới hạn: có thể gây mở nhầm workspace, chưa ghi nhận người dùng thực sự mở nhầm.',
   'Steps: so sánh AGENTS.md, CLAUDE.md:10, docs/DECISIONS.md D-015.\nExpected: hướng dẫn hiện hành dùng C: hoặc relative path.\nActual: CLAUDE.md vẫn ghi D:; phần docs khác đã đồng bộ; retest một phần.',
   'Low', 'OPEN', '', ''],
];
bug.getRange('A3:G5').values = defects;
bug.getRange('A3:G5').format.verticalAlignment = 'top';
bug.getRange('B3:C5').format.wrapText = true;
bug.getRange('A3:A5').format.columnWidth = 19;
bug.getRange('B3:B5').format.columnWidth = 78;
bug.getRange('C3:C5').format.columnWidth = 78;
bug.getRange('D3:G5').format.columnWidth = 19;
bug.getRange('A3:G5').format.rowHeight = 172;
bugWb.recalculate();
const bugOut = outDir + '/SnapDoor_IoT_Bug_Report.xlsx';
await (await SpreadsheetFile.exportXlsx(bugWb)).save(bugOut);
console.log('BUG_WORKBOOK', bugOut);
