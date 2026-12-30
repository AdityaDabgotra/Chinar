// Regenerate the checked-in PNG, ICO and WiX bitmaps from the playground SVG.
// Run from the project root with sharp 0.35.5 available to Node.
const { writeFileSync } = require('node:fs');
const sharp = require('sharp');
const leaf = size => sharp('web/leaf.svg', {density:288}).resize(size,size).png().toBuffer();

async function icons() {
  const sizes = [16,24,32,48,64,128,256];
  const frames = await Promise.all(sizes.map(leaf));
  writeFileSync('vscode/icon.png', frames.at(-1));
  // An ICO directory followed by the PNG frames.
  const header = Buffer.alloc(6 + 16*sizes.length);
  header.writeUInt16LE(1,2);
  header.writeUInt16LE(sizes.length,4);
  let offset = header.length;
  frames.forEach((png,i)=>{
    const at = 6+16*i;
    header[at] = header[at+1] = sizes[i] % 256;
    header.writeUInt16LE(1,at+4);
    header.writeUInt16LE(32,at+6);
    header.writeUInt32LE(png.length,at+8);
    header.writeUInt32LE(offset,at+12);
    offset += png.length;
  });
  writeFileSync('packaging/chinar.ico',Buffer.concat([header,...frames]));
}

async function bitmap(name,height,size,left,top) {
  const width = 493;
  const layers = [];
  if (name==='dialog') {
    layers.push({input:{create:{width:158,height,channels:3,background:'#22272e'}},left:0,top:0});
  }
  layers.push({input:await leaf(size),left,top});
  const rgb = await sharp({create:{width,height,channels:3,background:'#ffffff'}})
    .composite(layers).removeAlpha().raw().toBuffer();
  // Windows 24-bit BMP uses bottom-up BGR rows aligned to four bytes.
  const stride = (width*3+3)&~3;
  const bmp = Buffer.alloc(54+stride*height);
  bmp.write('BM');
  bmp.writeUInt32LE(bmp.length,2);
  bmp.writeUInt32LE(54,10);
  bmp.writeUInt32LE(40,14);
  bmp.writeUInt32LE(width,18);
  bmp.writeUInt32LE(height,22);
  bmp.writeUInt16LE(1,26);
  bmp.writeUInt16LE(24,28);
  for (let y=0;y<height;y++) {
    for (let x=0;x<width;x++) {
      const from=(y*width+x)*3, to=54+(height-y-1)*stride+x*3;
      bmp[to]=rgb[from+2];
      bmp[to+1]=rgb[from+1];
      bmp[to+2]=rgb[from];
    }
  }
  writeFileSync('packaging/'+name+'.bmp',bmp);
}

Promise.all([icons(),bitmap('dialog',312,110,24,101),bitmap('banner',58,44,434,7)])
  .catch(error=>{console.error(error);process.exitCode=1;});
