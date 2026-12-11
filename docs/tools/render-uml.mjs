#!/usr/bin/env node
// Генератор PNG-изображений поведенческих и структурных UML-диаграмм «ПаркУчёт» из PlantUML через Kroki API.
// Запуск из корня репозитория: node docs/tools/render-uml.mjs

import fs from 'node:fs';
import path from 'node:path';
import https from 'node:https';
import { fileURLToPath } from 'node:url';

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const docsDir = path.resolve(__dirname, '..');
const umlDir = path.join(docsDir, 'uml');
const imgDir = path.join(docsDir, 'images');

fs.mkdirSync(imgDir, { recursive: true });

const jobs = [
  { src: 'use-case.puml', dst: 'usecase.png' },
  { src: 'activity.puml', dst: 'activity.png' },
  { src: 'state.puml', dst: 'state.png' },
  { src: 'sequence.puml', dst: 'sequence.png' },
  { src: 'class.puml', dst: 'class.png' },
  { src: 'component.puml', dst: 'component.png' },
  { src: 'deployment.puml', dst: 'deployment.png' },
];

function renderPlantUml(sourceText) {
  return new Promise((resolve, reject) => {
    const body = Buffer.from(sourceText, 'utf8');
    const req = https.request(
      'https://kroki.io/plantuml/png',
      {
        method: 'POST',
        headers: {
          'Content-Type': 'text/plain; charset=utf-8',
          'Content-Length': body.length,
        },
      },
      (res) => {
        const chunks = [];
        res.on('data', (chunk) => chunks.push(chunk));
        res.on('end', () => {
          const buf = Buffer.concat(chunks);
          if (res.statusCode !== 200) {
            reject(new Error(`Kroki HTTP ${res.statusCode}: ${buf.toString('utf8')}`));
            return;
          }
          resolve(buf);
        });
      }
    );
    req.on('error', reject);
    req.write(body);
    req.end();
  });
}

for (const job of jobs) {
  const srcPath = path.join(umlDir, job.src);
  const dstPath = path.join(imgDir, job.dst);
  const source = fs.readFileSync(srcPath, 'utf8');
  const png = await renderPlantUml(source);
  fs.writeFileSync(dstPath, png);
  console.log(`Rendered ${job.src} -> images/${job.dst} (${png.length} bytes)`);
}
