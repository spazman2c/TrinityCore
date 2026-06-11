#!/usr/bin/env node

const fs = require("fs/promises");
const path = require("path");
const dxt = require("dxt-js");
let sharp;

try {
  sharp = require("sharp");
} catch (error) {
  console.error("Missing dependency: sharp. Install it in the repo root before running this script.");
  process.exit(1);
}

const DXT5_FLAGS = dxt.flags.DXT5 | dxt.flags.ColourClusterFit | dxt.flags.ColourMetricPerceptual;

function writeUInt32LE(buffer, offset, value) {
  buffer.writeUInt32LE(value >>> 0, offset);
}

async function rgbaFromImage(input, width, height, options = {}) {
  let image = sharp(input).resize(width, height, {
    fit: options.fit || "cover",
    position: options.position || "centre",
    background: options.background || { r: 0, g: 0, b: 0, alpha: 0 },
  });

  if (options.blur) {
    image = image.blur(options.blur);
  }

  return image.ensureAlpha().raw().toBuffer();
}

function compressDxt5(rgba, width, height) {
  const compressed = dxt.compress(new Uint8Array(rgba), width, height, DXT5_FLAGS);
  return Buffer.from(compressed);
}

async function writeBlp2Dxt5(input, output, width, height, options = {}) {
  const mipData = [];
  let mipWidth = width;
  let mipHeight = height;

  for (let level = 0; level < 16 && mipWidth >= 1 && mipHeight >= 1; level++) {
    const rgba = await rgbaFromImage(input, mipWidth, mipHeight, options);
    mipData.push(compressDxt5(rgba, mipWidth, mipHeight));
    if (mipWidth === 1 && mipHeight === 1) {
      break;
    }
    mipWidth = Math.max(1, Math.floor(mipWidth / 2));
    mipHeight = Math.max(1, Math.floor(mipHeight / 2));
  }

  const headerSize = 4 + 4 + 4 + 4 + 4 + 16 * 4 + 16 * 4;
  const header = Buffer.alloc(headerSize);
  header.write("BLP2", 0, "ascii");
  writeUInt32LE(header, 4, 1);
  header.writeUInt8(2, 8); // DirectX compression.
  header.writeUInt8(8, 9); // 8-bit alpha.
  header.writeUInt8(7, 10); // DXT5 interpolated alpha.
  header.writeUInt8(1, 11); // Has mipmaps.
  writeUInt32LE(header, 12, width);
  writeUInt32LE(header, 16, height);

  let offset = headerSize;
  for (let i = 0; i < mipData.length; i++) {
    writeUInt32LE(header, 20 + i * 4, offset);
    writeUInt32LE(header, 84 + i * 4, mipData[i].length);
    offset += mipData[i].length;
  }

  await fs.mkdir(path.dirname(output), { recursive: true });
  await fs.writeFile(output, Buffer.concat([header, ...mipData]));
}

async function main() {
  const [input, output, widthArg, heightArg] = process.argv.slice(2);
  if (!input || !output || !widthArg || !heightArg) {
    console.error("Usage: build-glue-blp.js <input.png> <output.blp> <width> <height>");
    process.exit(1);
  }

  await writeBlp2Dxt5(input, output, Number(widthArg), Number(heightArg));
  console.log(`Wrote ${output}`);
}

main().catch((error) => {
  console.error(error);
  process.exit(1);
});
