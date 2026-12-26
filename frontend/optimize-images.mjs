// Prepare smaller variants at build time. The original PNGs and saved profile URLs stay intact.
import { readdir, stat, writeFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';
import { join } from 'node:path';
import sharp from 'sharp';

const dist = fileURLToPath(new URL('./dist/', import.meta.url));
const variants = {};
let original = 0;
let optimized = 0;
for (const name of await readdir(dist, { recursive: true })) {
  if (!name.endsWith('.png')) continue;
  const file = join(dist, name);
  const size = (await stat(file)).size;
  if (size < 100_000) continue;

  // These controls are small even on high-density screens. Keep full-size backgrounds.
  const small = /^(avatars\/|modes\/|logo\.png)/.test(name);
  const width = small ? 320 : name === 'Hint_Button.png' ? 768 : undefined;
  const img = sharp(file);
  if (width) img.resize({ width, withoutEnlargement: true });
  const webp = await img.webp({ quality: small ? 88 : 84, effort: 4 }).toBuffer();
  if (webp.length >= size) continue;
  await writeFile(file + '.webp', webp);
  variants['/' + name] = name + '.webp';
  original += size;
  optimized += webp.length;
}
await writeFile(join(dist, 'image-variants.json'), JSON.stringify(variants));
console.log('WebP variants:', Object.keys(variants).length, 'images,', original, '->', optimized, 'bytes');
