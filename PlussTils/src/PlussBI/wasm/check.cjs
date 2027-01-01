// Draws every request in cases/ with the WebAssembly plot engine. With --write it stores the pictures beside the requests as the
// expected output; without it it checks that the pictures match what is stored. The editor's tests draw the same requests with the
// native build and compare them with the stored pictures, so the module and the editor cannot drift apart unnoticed.
//
//   node check.cjs <folder with plot_engine_node.js> [--write]
const fs = require('fs'), path = require('path');
const [, , built, flag] = process.argv;
const factory = require(path.resolve(built, 'plot_engine_node.js'));
factory().then(engine => {
  const draw = request => {
    const text = JSON.stringify(request), size = engine.lengthBytesUTF8(text) + 1, at = engine._malloc(size);
    engine.stringToUTF8(text, at, size);
    const answer = engine.UTF8ToString(engine._pluss_draw(at));
    engine._free(at);
    return answer;
  };
  const folder = path.join(__dirname, 'cases');
  let wrong = 0;
  for (const file of fs.readdirSync(folder).filter(f => f.endsWith('.json')).sort()) {
    const picture = draw(JSON.parse(fs.readFileSync(path.join(folder, file), 'utf8')));
    const expected = path.join(folder, file.replace(/\.json$/, picture.charCodeAt(0) === 1 ? '.error' : '.svg'));
    if (flag === '--write') fs.writeFileSync(expected, picture.charCodeAt(0) === 1 ? picture.slice(1) : picture);
    else if (!fs.existsSync(expected) || fs.readFileSync(expected, 'utf8') !== (picture.charCodeAt(0) === 1 ? picture.slice(1) : picture)) { console.log('differs:', file); ++wrong; }
  }
  console.log(wrong ? `${wrong} pictures differ` : 'all pictures match');
  process.exit(wrong ? 1 : 0);
});
