(function () {
  'use strict';

  const LEVEL_ALLOVEM_B64 =
    'BQMHBAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAICAgICAAAAAAAAAAAAAAAAAAAAAgUBAQIAAAAAAAAAAAAAAAAAAAACAQQEAgACAgIAAAAAAAAAAAAAAAIBBAECAAIDAgAAAAAAAAAAAAAAAgICAQICAgMCAAAAAAAAAAAAAAAAAgIBAQEBAwIAAAAAAAAAAAAAAAACAQEBAgEBAgAAAAAAAAAAAAAAAAIBAQECAgICAAAAAAAAAAAAAAAAAgICAgIAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAENAwAAAgICAgICAgAAAAAAAAAAAAAAAAACAQEBAQECAgICAgIAAAAAAAAAAAIBBAEBAQEBAQEBAgAAAAAAAAAAAgEBAQIBAgECAgECAAAAAAAAAAACAgIBAgECAQEBAQIAAAAAAAAAAAIBAQECAQIDAQIBAgAAAAAAAAAAAgECAQEBAQEBAgECAAAAAAAAAAACAQEBAgICAgECAQIAAAAAAAAAAAICAgEBAQEBAQEBAgAAAAAAAAAAAAACAgICAgECAQICAAAAAAAAAAAAAAAAAAACAQEBAgAAAAAAAAAAAAAAAAAAAAICAgICAAAAAAAAAAQICAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAICAgICAgICAgAAAAAAAAAAAAAAAgEBAQEBAQECAAAAAAAAAAAAAAACBAICAgEBAQIAAAAAAAAAAAACAgIBAQQBAQQBAgAAAAAAAAAAAAIBAQEBAgEEAQECAAAAAAAAAAAAAgEBAQECAQEBAgIAAAAAAAAAAAACAwMDAwICAgICAAAAAAAAAAAAAAICAgICAgAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAQMCQAAAAICAgICAgICAgIAAAAAAAAAAAAAAgEBAQEBAQEBAgAAAAAAAAAAAAACAQICAgIBAgECAAAAAAAAAAAAAAIBAQEBAQEBAQICAgICAgIAAAICAgMCAgICAQIBAgEBAQEBAgAAAgEBAQIBAQIBAgICBAQEBAECAAACAQEBAQEBAQEBAQEBAQIBAQIAAgIBAgICAgECAQICAgEBAQEBAgACAwEBAgACAQIBAgECAgIBAgICAAIDAQECAAIBAQEBAQEBAgECAAAAAgMBAQIAAgICAgICAgEBAQIAAAACAgICAgAAAAAAAAACAgICAgAA/wEFAQECAwQFAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAEFAQECAgIFAAAAAAAAAAAAAAAAAAAAAQEBAgEAAAAAAAAAAAAAAAAAAAAAAAMEAQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA==';

  const CUSTOM_LEVEL_B64 = '';

  const W = 320;
  const H = 200;
  const CELL = 16;
  const ROWS = 12;
  const COLS = 20;
  const STORAGE_KEY = 'tileTrialBoxes_v1';

  /** Grid cell values (tile.c). GUY is not stored on the grid in this port — drawn separately. */
  const TILE = { FLOOR: 1, WALL: 2, HOLE: 3, BOX: 4, GUY: 5, FILL: 6 };
  const DRAW = TILE;

  const DIR = { UP: 1, RIGHT: 2, DOWN: 3, LEFT: 4 };

  const LOAD = { OK: 0, ERR: 1, ALL_DONE: 2 };

  const canvas = document.getElementById('screen');
  const ctx = canvas.getContext('2d', { willReadFrequently: true });
  ctx.imageSmoothingEnabled = false;

  /** BMP chroma: skip these RGB values when drawing “transparent” sprites. */
  const KEY_R = 0;
  const KEY_G = 0;
  const KEY_B = 0;

  /** 1px gutter between 16×16 cells in tile.bmp (matches PCX_Get_Sprite layout). */
  const SHEET_GAP = 1;

  function sheetSlot(col, row) {
    const step = CELL + SHEET_GAP;
    return { sx: 1 + col * step, sy: 1 + row * step };
  }

  /**
   * Sprite rectangles in graphics/tile.bmp — mirrors PCX_Get_Sprite in tile.c.
   */
  const SPR = {
    guyFrame(f) {
      const i = f & 3;
      return sheetSlot(i, 0);
    },
    block() { return sheetSlot(0, 1); },
    fill() { return sheetSlot(1, 1); },
    hole() { return sheetSlot(0, 2); },
    wall() { return sheetSlot(1, 2); },
    floor() { return sheetSlot(2, 2); },
  };

  function b64ToBytes(b64) {
    if (!b64) return null;
    const bin = atob(b64);
    const out = new Uint8Array(bin.length);
    for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i);
    return out;
  }

  const assets = {};
  const levelAllovem = b64ToBytes(LEVEL_ALLOVEM_B64);
  const levelCustom = b64ToBytes(CUSTOM_LEVEL_B64);

  const game = {
    sheet: null,
    backImg: null,
    guyx: 0,
    guyy: 0,
    boxnum: 0,
    under: null,
    work: null,
    l: 1,
    currentLevel: 1,
    guyFrame: 2,
  };

  function setErr(msg) {
    const el = document.getElementById('err');
    if (el) el.textContent = msg || '';
  }

  function loadAssetUrl(name) {
    const emb = window.__TILE_EMBEDDED_ASSETS__;
    if (emb !== null && typeof emb === 'object' && emb[name.toLowerCase()]) {
      return emb[name.toLowerCase()];
    }
    return 'graphics/' + name + '.bmp';
  }

  function loadImage(name) {
    return new Promise((resolve, reject) => {
      const img = new Image();
      img.onload = () => resolve(img);
      img.onerror = () => reject(new Error('Failed to load ' + name));
      img.src = loadAssetUrl(name);
    });
  }

  function loadAllImages() {
    const names = ['open', 'intro', 'back', 'tile', 'pc1', 'pc2', 'pc3', 'win'];
    return Promise.all(names.map((n) => loadImage(n).then((img) => { assets[n] = img; })));
  }

  function delay(ms) {
    return new Promise((r) => setTimeout(r, ms));
  }

  function drawBmpFull(img) {
    ctx.drawImage(img, 0, 0, W, H);
  }

  const scratch = document.createElement('canvas');
  scratch.width = scratch.height = CELL;
  const sctx = scratch.getContext('2d');

  function drawSprite16(dstCtx, srcImg, sx, sy, dx, dy, trans) {
    if (!trans) {
      dstCtx.drawImage(srcImg, sx, sy, CELL, CELL, dx, dy, CELL, CELL);
      return;
    }
    sctx.clearRect(0, 0, CELL, CELL);
    sctx.drawImage(srcImg, sx, sy, CELL, CELL, 0, 0, CELL, CELL);
    const src = sctx.getImageData(0, 0, CELL, CELL);
    const dest = dstCtx.getImageData(dx, dy, CELL, CELL);
    for (let i = 0; i < CELL * CELL; i++) {
      const j = i * 4;
      const r = src.data[j];
      const g = src.data[j + 1];
      const b = src.data[j + 2];
      const a = src.data[j + 3];
      if (a === 0) continue;
      if (r === KEY_R && g === KEY_G && b === KEY_B) continue;
      dest.data[j] = r;
      dest.data[j + 1] = g;
      dest.data[j + 2] = b;
      dest.data[j + 3] = 255;
    }
    dstCtx.putImageData(dest, dx, dy);
  }

  function readBoxes(pack) {
    try {
      const raw = localStorage.getItem(STORAGE_KEY);
      const o = raw ? JSON.parse(raw) : {};
      const b0 = typeof o.b0 === 'number' ? o.b0 : 1;
      const b1 = typeof o.b1 === 'number' ? o.b1 : 1;
      if (pack === 1) return { level: b0, other: b1 };
      return { level: b1, other: b0 };
    } catch (e) {
      return { level: 1, other: 1 };
    }
  }

  function writeBoxes(pack, level, other) {
    try {
      const raw = localStorage.getItem(STORAGE_KEY);
      const o = raw ? JSON.parse(raw) : {};
      if (pack === 1) {
        o.b0 = level;
        o.b1 = other;
      } else {
        o.b0 = other;
        o.b1 = level;
      }
      localStorage.setItem(STORAGE_KEY, JSON.stringify(o));
    } catch (e) { /* ignore */ }
  }

  function cloneGridFromLevel(buf, off) {
    game.under = [];
    game.work = [];
    for (let y = 0; y < ROWS; y++) {
      game.under[y] = [];
      game.work[y] = [];
      for (let x = 0; x < COLS; x++) {
        const v = buf[off + y * COLS + x];
        game.under[y][x] = v;
        game.work[y][x] = v;
        if (game.work[y][x] === TILE.BOX) game.under[y][x] = TILE.FLOOR;
        else if (game.work[y][x] === TILE.GUY) game.under[y][x] = game.work[y][x] = TILE.FLOOR;
      }
    }
  }

  function fScreen() {
    drawBmpFull(game.backImg);
    for (let iy = 0; iy < ROWS; iy++) {
      for (let ix = 0; ix < COLS; ix++) {
        const t = game.work[iy][ix];
        const px = ix * CELL;
        const py = iy * CELL;
        switch (t) {
          case TILE.FLOOR:
            drawSprite16(ctx, game.sheet, SPR.floor().sx, SPR.floor().sy, px, py, false);
            break;
          case TILE.WALL:
            drawSprite16(ctx, game.sheet, SPR.wall().sx, SPR.wall().sy, px, py, true);
            break;
          case TILE.HOLE:
            drawSprite16(ctx, game.sheet, SPR.hole().sx, SPR.hole().sy, px, py, false);
            break;
          case TILE.BOX:
            drawSprite16(ctx, game.sheet, SPR.floor().sx, SPR.floor().sy, px, py, false);
            drawSprite16(ctx, game.sheet, SPR.block().sx, SPR.block().sy, px, py, true);
            break;
          case TILE.FILL:
            drawSprite16(ctx, game.sheet, SPR.fill().sx, SPR.fill().sy, px, py, false);
            break;
          default: break;
        }
      }
    }
    const g = SPR.guyFrame(game.guyFrame);
    drawSprite16(ctx, game.sheet, g.sx, g.sy, game.guyx * CELL, game.guyy * CELL, true);
  }

  function draw(kind) {
    let sx;
    let sy;
    let tr;
    switch (kind) {
      case DRAW.FLOOR: sx = SPR.floor().sx; sy = SPR.floor().sy; tr = false; break;
      case DRAW.WALL: sx = SPR.wall().sx; sy = SPR.wall().sy; tr = true; break;
      case DRAW.HOLE: sx = SPR.hole().sx; sy = SPR.hole().sy; tr = false; break;
      case DRAW.BOX: sx = SPR.block().sx; sy = SPR.block().sy; tr = true; break;
      case DRAW.GUY: {
        const gf = SPR.guyFrame(game.guyFrame);
        sx = gf.sx;
        sy = gf.sy;
        tr = true;
        break;
      }
      case DRAW.FILL: sx = SPR.fill().sx; sy = SPR.fill().sy; tr = false; break;
      default: return;
    }
    drawSprite16(ctx, game.sheet, sx, sy, game.guyx * CELL, game.guyy * CELL, tr);
  }

  /** After push: box on “beyond”, guy stepped two cells; same draw order as tile.c. */
  function animatePushVertical(dy) {
    const u = game.under;
    if (dy === -1) {
      game.guyy -= 2;
      draw(DRAW.BOX);
      game.guyy++;
      draw(u[game.guyy][game.guyx]);
      draw(DRAW.GUY);
      game.guyy++;
      draw(u[game.guyy][game.guyx]);
      game.guyy--;
    } else {
      game.guyy += 2;
      draw(DRAW.BOX);
      game.guyy--;
      draw(u[game.guyy][game.guyx]);
      draw(DRAW.GUY);
      game.guyy--;
      draw(u[game.guyy][game.guyx]);
      game.guyy++;
    }
  }

  function animatePushHorizontal(dx) {
    const u = game.under;
    if (dx === 1) {
      game.guyx += 2;
      draw(DRAW.BOX);
      game.guyx--;
      draw(u[game.guyy][game.guyx]);
      draw(DRAW.GUY);
      game.guyx--;
      draw(u[game.guyy][game.guyx]);
      game.guyx++;
    } else {
      game.guyx -= 2;
      draw(DRAW.BOX);
      game.guyx++;
      draw(u[game.guyy][game.guyx]);
      draw(DRAW.GUY);
      game.guyx++;
      draw(u[game.guyy][game.guyx]);
      game.guyx--;
    }
  }

  function animateHoleFillVertical(dy) {
    const w = game.work;
    const u = game.under;
    if (dy === -1) {
      game.boxnum--;
      u[game.guyy - 2][game.guyx] = w[game.guyy - 2][game.guyx] = TILE.FILL;
      w[game.guyy - 1][game.guyx] = u[game.guyy - 1][game.guyx];
      game.guyy -= 2;
      draw(DRAW.FILL);
      game.guyy++;
      draw(u[game.guyy][game.guyx]);
      draw(DRAW.GUY);
      game.guyy++;
      draw(u[game.guyy][game.guyx]);
      game.guyy--;
    } else {
      game.boxnum--;
      u[game.guyy + 2][game.guyx] = w[game.guyy + 2][game.guyx] = TILE.FILL;
      w[game.guyy + 1][game.guyx] = u[game.guyy + 1][game.guyx];
      game.guyy += 2;
      draw(DRAW.FILL);
      game.guyy--;
      draw(u[game.guyy][game.guyx]);
      draw(DRAW.GUY);
      game.guyy--;
      draw(u[game.guyy][game.guyx]);
      game.guyy++;
    }
  }

  function animateHoleFillHorizontal(dx) {
    const w = game.work;
    const u = game.under;
    if (dx === 1) {
      game.boxnum--;
      u[game.guyy][game.guyx + 2] = w[game.guyy][game.guyx + 2] = TILE.FILL;
      w[game.guyy][game.guyx + 1] = u[game.guyy][game.guyx + 1];
      game.guyx += 2;
      draw(DRAW.FILL);
      game.guyx--;
      draw(u[game.guyy][game.guyx]);
      draw(DRAW.GUY);
      game.guyx--;
      draw(u[game.guyy][game.guyx]);
      game.guyx++;
    } else {
      game.boxnum--;
      u[game.guyy][game.guyx - 2] = w[game.guyy][game.guyx - 2] = TILE.FILL;
      w[game.guyy][game.guyx - 1] = u[game.guyy][game.guyx - 1];
      game.guyx -= 2;
      draw(DRAW.FILL);
      game.guyx++;
      draw(u[game.guyy][game.guyx]);
      draw(DRAW.GUY);
      game.guyx++;
      draw(u[game.guyy][game.guyx]);
      game.guyx--;
    }
  }

  function tryMove(dx, dy, guyFrame) {
    const w = game.work;
    const u = game.under;
    game.guyFrame = guyFrame;
    draw(DRAW.GUY);

    const nx = game.guyx + dx;
    const ny = game.guyy + dy;
    if (nx < 0 || nx >= COLS || ny < 0 || ny >= ROWS) return;

    const t = w[ny][nx];
    if (t === TILE.FLOOR || t === TILE.HOLE || t === TILE.FILL) {
      draw(w[game.guyy][game.guyx]);
      game.guyx = nx;
      game.guyy = ny;
      draw(DRAW.GUY);
      return;
    }

    if (t !== TILE.BOX) return;

    const bx = game.guyx + 2 * dx;
    const by = game.guyy + 2 * dy;
    if (bx < 0 || bx >= COLS || by < 0 || by >= ROWS) return;

    const beyond = w[by][bx];
    if (beyond === TILE.FLOOR || beyond === TILE.FILL) {
      w[by][bx] = TILE.BOX;
      w[ny][nx] = u[ny][nx];
      if (dy !== 0) animatePushVertical(dy);
      else animatePushHorizontal(dx);
      return;
    }
    if (beyond === TILE.HOLE) {
      if (dy !== 0) animateHoleFillVertical(dy);
      else animateHoleFillHorizontal(dx);
    }
  }

  function move(dir) {
    switch (dir) {
      case DIR.UP: tryMove(0, -1, 0); break;
      case DIR.RIGHT: tryMove(1, 0, 1); break;
      case DIR.DOWN: tryMove(0, 1, 2); break;
      case DIR.LEFT: tryMove(-1, 0, 3); break;
      default: break;
    }
  }

  /**
   * Scattered dissolve: sample random coords and paint 1px from RGBA buffer (DOS tile.c style).
   * @param {Uint8ClampedArray} rgba - getImageData(...).data for W×H
   * @param {{ outerEnd: number, innerEnd: number, rafFrames: number }} opts
   */
  function paintDissolveFromRgba(rgba, opts) {
    const outerEnd = opts.outerEnd;
    const innerEnd = opts.innerEnd;
    const rafFrames = opts.rafFrames;
    let frame = 0;
    return new Promise((resolve) => {
      function tick() {
        frame++;
        for (let index = 1; index < outerEnd; index++) {
          for (let nest = 1; nest < innerEnd; nest++) {
            const x = (Math.random() * (index << 4) | 0) + 160 - (index << 3);
            const y = (Math.random() * (index * 10) | 0) + 100 - (index * 5);
            if (x < 0 || x >= W || y < 0 || y >= H) continue;
            const ox = (y * W + x) * 4;
            ctx.fillStyle = 'rgb(' + rgba[ox] + ',' + rgba[ox + 1] + ',' + rgba[ox + 2] + ')';
            ctx.fillRect(x, y, 1, 1);
          }
        }
        if (frame < rafFrames) requestAnimationFrame(tick);
        else resolve();
      }
      tick();
    });
  }

  function rgbaFromCanvasImage(img) {
    const tmp = document.createElement('canvas');
    tmp.width = W;
    tmp.height = H;
    const t = tmp.getContext('2d');
    t.drawImage(img, 0, 0, W, H);
    return t.getImageData(0, 0, W, H).data;
  }

  /** One-shot scatter (original win screen: full loops in a single frame). */
  function scatterPixelsSync(rgba, outerEnd, innerEnd) {
    for (let loop = 1; loop < outerEnd; loop++) {
      for (let nest = 1; nest < innerEnd; nest++) {
        const x = (Math.random() * (loop << 4) | 0) + 160 - (loop << 3);
        const y = (Math.random() * (loop * 10) | 0) + 100 - (loop * 5);
        if (x < 0 || x >= W || y < 0 || y >= H) continue;
        const o = (y * W + x) * 4;
        ctx.fillStyle = 'rgb(' + rgba[o] + ',' + rgba[o + 1] + ',' + rgba[o + 2] + ')';
        ctx.fillRect(x, y, 1, 1);
      }
    }
  }

  function dissolveThen() {
    return paintDissolveFromRgba(rgbaFromCanvasImage(game.backImg), {
      outerEnd: 25,
      innerEnd: 800,
      rafFrames: 8,
    });
  }

  function waitKey() {
    return new Promise((resolve) => {
      function onKey() {
        window.removeEventListener('keydown', onKey);
        resolve();
      }
      window.addEventListener('keydown', onKey);
    });
  }

  function loadLevel(levelNum) {
    const buf = game.l === 1 ? levelAllovem : levelCustom;
    if (!buf || buf.length < 4) {
      setErr(game.l === 2 ? 'Custom levels not embedded. Set CUSTOM_LEVEL_B64 or choose the campaign.' : 'Missing level data.');
      return LOAD.ERR;
    }
    const numlevs = buf[0];
    if (levelNum - 1 > numlevs) {
      return LOAD.ALL_DONE;
    }
    const off = 1 + (levelNum - 1) * 243;
    game.boxnum = buf[off];
    game.guyx = buf[off + 1] - 1;
    game.guyy = buf[off + 2] - 1;
    cloneGridFromLevel(buf, off + 3);
    drawBmpFull(game.backImg);
    fScreen();
    return LOAD.OK;
  }

  function showWinScreen() {
    drawBmpFull(assets.win);
    scatterPixelsSync(rgbaFromCanvasImage(assets.win), 25, 6000);
    drawBmpFull(assets.win);
  }

  /** Reset campaign level to 1 after all levels cleared; preserve other pack’s progress byte. */
  function resetPackProgressAfterWin() {
    const bx = readBoxes(game.l);
    writeBoxes(game.l, 1, bx.other);
  }

  async function runWinFlow() {
    showWinScreen();
    resetPackProgressAfterWin();
    await waitKey();
  }

  let menuSel = 0;
  function drawMenu() {
    const pics = [assets.pc1, assets.pc2, assets.pc3];
    drawBmpFull(pics[menuSel]);
  }

  function menue() {
    return new Promise((resolve) => {
      menuSel = 0;
      drawMenu();
      function onKey(e) {
        if (e.key === 'ArrowUp') {
          if (menuSel > 0) menuSel--;
          drawMenu();
          e.preventDefault();
        } else if (e.key === 'ArrowDown') {
          if (menuSel < 2) menuSel++;
          drawMenu();
          e.preventDefault();
        } else if (e.key === 'Enter') {
          window.removeEventListener('keydown', onKey);
          if (menuSel === 0) { game.l = 1; resolve(0); }
          else if (menuSel === 1) {
            alert('The DOS level editor (maker.exe) is not included in this browser port.');
            resolve(2);
          } else { game.l = 2; resolve(0); }
        } else if (e.key === 'Escape') {
          window.removeEventListener('keydown', onKey);
          resolve(1);
        }
      }
      window.addEventListener('keydown', onKey);
    });
  }

  let playing = false;
  let gameKeyHandler = null;

  async function runPlaySession() {
    game.sheet = assets.tile;
    game.backImg = assets.back;
    const b = readBoxes(game.l);
    game.currentLevel = b.level;
    drawBmpFull(game.backImg);

    let resolveSession;
    const sessionDone = new Promise((r) => { resolveSession = r; });
    let sessionEnded = false;

    function endSession() {
      if (sessionEnded) return;
      sessionEnded = true;
      playing = false;
      if (gameKeyHandler) {
        window.removeEventListener('keydown', gameKeyHandler);
        gameKeyHandler = null;
      }
      resolveSession();
    }

    const advanceOrReload = async (sameLevel) => {
      await dissolveThen();
      drawBmpFull(game.backImg);
      let code;
      if (sameLevel) {
        code = loadLevel(game.currentLevel);
      } else {
        const bx = readBoxes(game.l);
        if (game.l === 1) writeBoxes(game.l, game.currentLevel + 1, bx.other);
        else writeBoxes(game.l, bx.other, game.currentLevel + 1);
        game.currentLevel++;
        code = loadLevel(game.currentLevel);
      }
      if (code === LOAD.ERR) endSession();
      else if (code === LOAD.ALL_DONE) {
        await runWinFlow();
        endSession();
      } else game.guyFrame = 2;
    };

    const code0 = loadLevel(game.currentLevel);
    if (code0 === LOAD.ERR) {
      endSession();
      await sessionDone;
      return;
    }
    if (code0 === LOAD.ALL_DONE) {
      await runWinFlow();
      endSession();
      await sessionDone;
      return;
    }
    game.guyFrame = 2;
    playing = true;

    gameKeyHandler = (e) => {
      if (!playing) return;
      const k = e.key;
      if (k === 'ArrowUp') { move(DIR.UP); e.preventDefault(); }
      else if (k === 'ArrowRight') { move(DIR.RIGHT); e.preventDefault(); }
      else if (k === 'ArrowDown') { move(DIR.DOWN); e.preventDefault(); }
      else if (k === 'ArrowLeft') { move(DIR.LEFT); e.preventDefault(); }
      else if (k === 'r' || k === 'R') {
        void advanceOrReload(true);
        e.preventDefault();
        return;
      } else if (k === 's' || k === 'S') {
        const bs = readBoxes(game.l);
        writeBoxes(game.l, 1, bs.other);
        game.currentLevel = 1;
        void advanceOrReload(true);
        e.preventDefault();
        return;
      } else if (k === 'Escape') {
        endSession();
        e.preventDefault();
        return;
      }

      if (game.boxnum <= 0) {
        void advanceOrReload(false);
      }
    };
    window.addEventListener('keydown', gameKeyHandler);

    await sessionDone;
  }

  async function main() {
    try {
      await loadAllImages();
    } catch (e) {
      setErr('Could not load images. Add BMP files under graphics/ or run .\\embed-tile-assets.ps1 (-InPlace embeds into tile-game.html; default writes tile-game-standalone.html).');
      return;
    }

    for (;;) {
      drawBmpFull(assets.open);
      await delay(2000);

      const ret = await menue();
      if (ret === 1) continue;
      if (ret === 2) continue;

      drawBmpFull(assets.intro);
      await waitKey();

      await runPlaySession();
    }
  }

  main();
})();

