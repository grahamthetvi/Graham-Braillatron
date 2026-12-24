/* The web page. Plain HTML with real labels, so it works with a screen reader. */

#ifndef EMBOSS_PAGE_H
#define EMBOSS_PAGE_H

static const char page_html[] = R"html(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Braillatron embosser</title>
<style>
:root { color-scheme: light dark; }
body { font: 1.25rem/1.5 system-ui, sans-serif; max-width: 36rem; margin: 0 auto; padding: 1rem; }
input, button { font: inherit; max-width: 100%; }
button { padding: .6rem 1.5rem; border: 2px solid; border-radius: .4rem; }
:focus-visible { outline: 4px solid; outline-offset: 3px; }
</style>
</head>
<body>
<main>
<h1>Braillatron embosser</h1>
<h2>Status</h2>
<p id="status" role="status">Checking.</p>
<h2>Print a file</h2>
<form id="form">
<p><label for="file">Braille file, ending in .brf</label><br>
<input type="file" id="file" accept=".brf" required aria-describedby="help"></p>
<p id="help">Best at 33 cells a line and 27 lines a page. Longer lines are wrapped. 2 MB at most.</p>
<p><button>Print</button></p>
</form>
<p id="result" role="alert"></p>
<h2>Good to know</h2>
<ul>
<li>The embosser gives one long beep, then starts. If it is stopped, it waits until someone presses Go on it.</li>
<li>To cancel, hold Go on the embosser for 2 seconds.</li>
<li>Anyone on this network can print here, and files are sent without encryption. Use the USB cable for private student documents.</li>
</ul>
</main>
<script>
const at = id => document.getElementById(id);
let sending = false;
const say = (id, text) => { if (at(id).textContent !== text) at(id).textContent = text; };
async function check() {
  if (!sending) {
    try { say('status', await (await fetch('/status')).text()); }
    catch { say('status', 'The embosser is not answering. Check that it is on.'); }
  }
  setTimeout(check, 4000);
}
at('form').addEventListener('submit', async event => {
  event.preventDefault();
  const file = at('file').files[0];
  if (sending || !file) return;
  if (!/\.brf$/i.test(file.name)) { say('result', 'Not sent. Choose a file that ends in .brf.'); return; }
  sending = true;
  say('result', 'Sending ' + file.name + '.');
  try {
    const answer = await fetch('/print', { method: 'POST', body: file,
      headers: { 'Content-Type': 'application/octet-stream', 'X-Braillatron': '1' } });
    say('result', await answer.text());
  } catch { say('result', 'Not sent. The connection was lost.'); }
  sending = false;
});
check();
</script>
</body>
</html>
)html";

#endif /* EMBOSS_PAGE_H */
