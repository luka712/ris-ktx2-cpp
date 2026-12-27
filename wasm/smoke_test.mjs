import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";

const __dirname = dirname(fileURLToPath(import.meta.url));
const repoRoot = resolve(__dirname, "..");
const modulePath = process.argv[2]
    ? resolve(process.argv[2])
    : resolve(repoRoot, "cmake-build-wasm-release/ris_ktx2.mjs");

const { default: createRisKtx2Module } = await import(pathToFileURL(modulePath).href);
const wasmPath = modulePath.replace(/\.mjs$/, ".wasm");
// Emscripten 7.0.5 does not read Module.wasmBinary unless it is listed in INCOMING_MODULE_JS_API,
// so load the .wasm bytes through instantiateWasm (Node cannot fetch file: URLs).
const wasmBytes = readFileSync(wasmPath);
const mod = await createRisKtx2Module({
    instantiateWasm(imports, receiveInstance) {
        WebAssembly.instantiate(wasmBytes, imports).then(({ instance, module }) =>
            receiveInstance(instance, module));
        return {};
    },
});

const VK_FORMAT_R5G6B5_UNORM_PACK16 = 4;
const VK_FORMAT_R8G8B8A8_UNORM = 37;

// 1. Free functions & logging
assert.equal(typeof mod.errorString(mod.KtxErrorCode.Success), "string");
assert.ok(mod.errorString(mod.KtxErrorCode.Success).length > 0);
assert.equal(mod.isLoggingEnabled(), false);

// 2. Load real BasisU UASTC file from test_files/ with OR-ed uint32_t create flags
const uastcBytes = new Uint8Array(readFileSync(resolve(repoRoot, "test_files/test_basis_uastc.ktx2")));
const loadFlags = mod.TextureCreateFlags.LoadImageData.value | mod.TextureCreateFlags.SkipKvData.value;
const uastcTex = mod.Ktx2Texture.createFromMemory(uastcBytes, loadFlags);
assert.equal(uastcTex.isValid(), true);
assert.equal(uastcTex.getLastError(), mod.KtxErrorCode.Success);
assert.ok(uastcTex.getWidth() > 0 && uastcTex.getHeight() > 0);
assert.equal(uastcTex.getDepth(), 1);
assert.equal(uastcTex.getNumLayers(), 1);
assert.equal(uastcTex.getNumFaces(), 1);
assert.equal(uastcTex.getColorModel(), mod.ColorModel.Uastc);
assert.equal(uastcTex.needsTranscoding(), true);
assert.ok(uastcTex.getDataSize() > 0);
const rawData = uastcTex.getData();
assert.ok(rawData instanceof Uint8Array);
assert.equal(rawData.byteLength, uastcTex.getDataSize());
const offsetRes = uastcTex.getImageOffset(0, 0, 0);
assert.equal(offsetRes.error, mod.KtxErrorCode.Success);
assert.ok(uastcTex.getImageSize(0) > 0);
const level0Img = uastcTex.getImage(0, 0, 0);
assert.ok(level0Img instanceof Uint8Array);
assert.equal(level0Img.byteLength, uastcTex.getImageSize(0));

console.log(
    `Loaded test_basis_uastc.ktx2: ${uastcTex.getWidth()}x${uastcTex.getHeight()}, ` +
    `levels=${uastcTex.getNumLevels()}, colorModel=${uastcTex.getColorModel().value}`
);

// 3. Direct-return createCopy() + transcodeBasis with default and OR-ed uint32_t flags
const bc7Copy = uastcTex.createCopy();
assert.equal(bc7Copy.isValid(), true);
assert.equal(bc7Copy.getLastError(), mod.KtxErrorCode.Success);

assert.equal(uastcTex.transcodeBasis(mod.TranscodeFormat.RGBA32), mod.KtxErrorCode.Success);
assert.equal(uastcTex.needsTranscoding(), false);
assert.equal(uastcTex.getVkFormat(), VK_FORMAT_R8G8B8A8_UNORM);
console.log(`Transcoded to RGBA32: vkFormat=${uastcTex.getVkFormat()}, dataSize=${uastcTex.getDataSize()}`);

const transcodeBitmask =
    mod.TranscodeFlags.HighQuality.value | mod.TranscodeFlags.TranscodeAlphaDataToOpaqueFormats.value;
assert.equal(bc7Copy.transcodeBasis(mod.TranscodeFormat.BC7_RGBA, transcodeBitmask), mod.KtxErrorCode.Success);
assert.equal(bc7Copy.needsTranscoding(), false);
assert.equal(bc7Copy.isCompressed(), true);
console.log(`Transcoded copy to BC7 (OR-ed flags): vkFormat=${bc7Copy.getVkFormat()}, dataSize=${bc7Copy.getDataSize()}`);

uastcTex.delete();
bc7Copy.delete();

// 4. Create Ktx2Texture from TextureCreateInfo, set image bytes, getImage, KV metadata, Zstd deflate, writeToMemory, reload
const info = new mod.TextureCreateInfo();
info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
info.baseWidth = 4;
info.baseHeight = 4;
info.baseDepth = 1;
info.numDimensions = 2;
info.numLevels = 1;
info.numLayers = 1;
info.numFaces = 1;
info.isArray = false;
info.generateMipmaps = false;
assert.equal(info.isCubemap, false);
info.isCubemap = true;
assert.equal(info.numFaces, 6);
assert.equal(info.isCubemap, true);
info.isCubemap = false;
assert.equal(info.numFaces, 1);
assert.equal(info.isCubemap, false);

const created = mod.Ktx2Texture.create(info);
assert.equal(created.isValid(), true);
assert.equal(created.getWidth(), 4);
assert.equal(created.getHeight(), 4);
assert.equal(created.getVkFormat(), VK_FORMAT_R8G8B8A8_UNORM);

const pixels = new Uint8Array(4 * 4 * 4);
for (let i = 0; i < pixels.length; i += 4) {
    pixels[i] = 255;
    pixels[i + 1] = 128;
    pixels[i + 2] = 64;
    pixels[i + 3] = 255;
}
assert.equal(created.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);

const img0 = created.getImage(0, 0, 0);
assert.ok(img0 instanceof Uint8Array);
assert.equal(img0.byteLength, 64);
assert.deepEqual(Array.from(img0.slice(0, 4)), [255, 128, 64, 255]);
assert.equal(created.getImage(99, 0, 0), null);

// KV metadata: string + raw bytes + findValue + deleteKVPair
assert.equal(created.addKVPairString("KTXwriter", "ris-ktx2-wasm"), mod.KtxErrorCode.Success);
const writerBytes = created.findValue("KTXwriter");
assert.ok(writerBytes instanceof Uint8Array);
const writerStr = new TextDecoder().decode(writerBytes).replace(/\0+$/, "");
assert.equal(writerStr, "ris-ktx2-wasm");

const customBytes = new Uint8Array([1, 2, 3, 4]);
assert.equal(created.addKVPair("customBin", customBytes), mod.KtxErrorCode.Success);
const foundBin = created.findValue("customBin");
assert.ok(foundBin instanceof Uint8Array);
assert.deepEqual(Array.from(foundBin), [1, 2, 3, 4]);

assert.equal(created.deleteKVPair("customBin"), mod.KtxErrorCode.Success);
assert.equal(created.findValue("customBin"), null);

// convertCompact() returning Ktx2Texture directly (VK_FORMAT_R5G6B5_UNORM_PACK16 = 4)
const compact = created.convertCompact(VK_FORMAT_R5G6B5_UNORM_PACK16);
assert.equal(compact.isValid(), true);
assert.equal(compact.getLastError(), mod.KtxErrorCode.Success);
assert.equal(compact.getVkFormat(), VK_FORMAT_R5G6B5_UNORM_PACK16);
assert.equal(compact.getElementSize(), 2);
assert.equal(compact.getDataSize(), 4 * 4 * 2);
compact.delete();

// Error-returning createCopy() on invalid texture
const emptyTex = new mod.Ktx2Texture();
const failedCopy = emptyTex.createCopy();
assert.equal(failedCopy.isValid(), false);
assert.equal(failedCopy.getLastError(), mod.KtxErrorCode.InvalidValue);
emptyTex.delete();
failedCopy.delete();

assert.equal(created.deflateZstd(3), mod.KtxErrorCode.Success);
assert.equal(created.getSupercompressionScheme(), mod.SupercompressionScheme.Zstd);

const serialized = created.writeToMemory();
assert.ok(serialized instanceof Uint8Array);
assert.ok(serialized.byteLength > 0);
console.log(`Serialized 4x4 Zstd KTX2 to ${serialized.byteLength} bytes`);

const headerOnly = mod.Ktx2Texture.createFromMemory(serialized, mod.TextureCreateFlags.NoFlags.value);
assert.equal(headerOnly.isValid(), true);
assert.equal(headerOnly.getSupercompressionScheme(), mod.SupercompressionScheme.Zstd);
headerOnly.delete();

const reloaded = mod.Ktx2Texture.createFromMemory(serialized, mod.TextureCreateFlags.LoadImageData.value);
assert.equal(reloaded.isValid(), true);
assert.equal(reloaded.getWidth(), 4);
assert.equal(reloaded.getHeight(), 4);
assert.equal(reloaded.getVkFormat(), VK_FORMAT_R8G8B8A8_UNORM);
assert.deepEqual(Array.from(reloaded.getData().slice(0, 4)), [255, 128, 64, 255]);

// 5. ASTC compression via AstcParams (single-threaded for WASM), decodeAstc, and reset()
const astcSrc = mod.Ktx2Texture.create(info);
assert.equal(astcSrc.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
const astcParams = new mod.AstcParams();
assert.equal(mod.AstcEncoderMode.Default.value, 0);
assert.equal(mod.AstcEncoderMode.Ldr.value, 1);
assert.equal(mod.AstcEncoderMode.Hdr.value, 2);
assert.equal(mod.AstcEncoderMode.Max.value, 2);
assert.equal(astcParams.mode, mod.AstcEncoderMode.Default);
astcParams.mode = mod.AstcEncoderMode.Ldr;
assert.equal(astcParams.mode, mod.AstcEncoderMode.Ldr);
astcParams.mode = mod.AstcEncoderMode.Default;
assert.equal(mod.AstcQualityLevel.Fastest.value, 0);
assert.equal(mod.AstcQualityLevel.Fast.value, 10);
assert.equal(mod.AstcQualityLevel.Medium.value, 60);
assert.equal(mod.AstcQualityLevel.Thorough.value, 98);
assert.equal(mod.AstcQualityLevel.Exhaustive.value, 100);
assert.equal(mod.AstcQualityLevel.Max.value, 100);
assert.equal(astcParams.qualityLevel, mod.AstcQualityLevel.Fastest);
astcParams.qualityLevel = mod.AstcQualityLevel.Medium;
assert.equal(astcParams.qualityLevel, mod.AstcQualityLevel.Medium);
astcParams.qualityLevel = mod.AstcQualityLevel.Fastest;
assert.equal(mod.AstcBlockDimension.D4x4.value, 0);
assert.equal(mod.AstcBlockDimension.D12x12.value, 13);
assert.equal(mod.AstcBlockDimension.D3x3x3.value, 14);
assert.equal(mod.AstcBlockDimension.D6x6x6.value, 23);
assert.equal(mod.AstcBlockDimension.Max.value, 23);
assert.equal(astcParams.blockDimension, mod.AstcBlockDimension.D4x4);
astcParams.blockDimension = mod.AstcBlockDimension.D6x6;
assert.equal(astcParams.blockDimension, mod.AstcBlockDimension.D6x6);
astcParams.blockDimension = mod.AstcBlockDimension.D4x4;
astcParams.threadCount = 1;
assert.equal(astcSrc.compressAstcEx(astcParams), mod.KtxErrorCode.Success);
assert.equal(astcSrc.getColorModel(), mod.ColorModel.Astc);
assert.equal(astcSrc.decodeAstc(), mod.KtxErrorCode.Success);
astcSrc.reset();
assert.equal(astcSrc.isValid(), false);

// 6. BasisParams + compressBasisEx (ETC1S and UASTC with threadCount = 1)
const etc1sTex = mod.Ktx2Texture.create(info);
assert.equal(etc1sTex.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
const etc1sParams = new mod.BasisParams();
etc1sParams.compressionLevel = 2;
etc1sParams.qualityLevel = 128;
etc1sParams.threadCount = 1;
assert.equal(etc1sTex.compressBasisEx(etc1sParams), mod.KtxErrorCode.Success);
assert.equal(etc1sTex.needsTranscoding(), true);
assert.equal(etc1sTex.getColorModel(), mod.ColorModel.Etc1s);
etc1sParams.delete();
etc1sTex.delete();

const uastcEncTex = mod.Ktx2Texture.create(info);
assert.equal(uastcEncTex.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
const uastcParams = new mod.BasisParams();
uastcParams.uastc = true;
uastcParams.uastcFlags = mod.UastcFlags.LevelFastest.value | mod.UastcFlags.FavorUastcError.value;
uastcParams.threadCount = 1;
assert.equal(uastcEncTex.compressBasisEx(uastcParams), mod.KtxErrorCode.Success);
assert.equal(uastcEncTex.needsTranscoding(), true);
assert.equal(uastcEncTex.getColorModel(), mod.ColorModel.Uastc);
uastcParams.delete();
uastcEncTex.delete();

// 7. threadCount = 8 is clamped to 1 on the single-threaded WASM build (no abort)
for (const uastc of [false, true]) {
    const t = mod.Ktx2Texture.create(info);
    assert.equal(t.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
    const bp = new mod.BasisParams();
    bp.uastc = uastc;
    if (!uastc) { bp.compressionLevel = 2; bp.qualityLevel = 128; }
    bp.threadCount = 8;
    assert.equal(t.compressBasisEx(bp), mod.KtxErrorCode.Success);
    assert.equal(t.getColorModel(), uastc ? mod.ColorModel.Uastc : mod.ColorModel.Etc1s);
    bp.delete();
    t.delete();
}
{
    const t = mod.Ktx2Texture.create(info);
    assert.equal(t.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
    const ap = new mod.AstcParams();
    ap.threadCount = 8;
    assert.equal(t.compressAstcEx(ap), mod.KtxErrorCode.Success);
    assert.equal(t.getColorModel(), mod.ColorModel.Astc);
    ap.delete();
    t.delete();
}
console.log("threadCount = 8 (ETC1S, UASTC, ASTC) compressed without abort");

info.delete();
created.delete();
reloaded.delete();
astcParams.delete();
astcSrc.delete();

// 8. Embind parity getters (KV pairs, raw KVData, DFD, orientation, componentInfo, generateMipmaps)
{
    const metaInfo = new mod.TextureCreateInfo();
    metaInfo.vkFormat = 37; // VK_FORMAT_R8G8B8A8_UNORM
    metaInfo.baseWidth = 4;
    metaInfo.baseHeight = 4;
    metaInfo.generateMipmaps = true;

    const metaTex = mod.Ktx2Texture.create(metaInfo);
    assert.equal(metaTex.isValid(), true);
    assert.equal(metaTex.getGenerateMipmaps(), true);
    assert.equal(metaTex.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
    assert.equal(metaTex.addKVPairString("KTXorientation", "rd"), mod.KtxErrorCode.Success);
    assert.equal(metaTex.addKVPairString("KTXwriter", "ris-ktx2-smoke"), mod.KtxErrorCode.Success);

    // DFD setters & getters (libktx forbids SRGB on non-SRGB VkFormat)
    assert.equal(metaTex.setTransferFunction(mod.TransferFunction.Srgb), mod.KtxErrorCode.InvalidOperation);
    assert.equal(metaTex.setTransferFunction(mod.TransferFunction.Itu), mod.KtxErrorCode.Success);
    assert.equal(metaTex.getTransferFunction().value, mod.TransferFunction.Itu.value);
    assert.equal(metaTex.setTransferFunction(mod.TransferFunction.Linear), mod.KtxErrorCode.Success);
    assert.equal(metaTex.getTransferFunction(), mod.TransferFunction.Linear);
    assert.equal(metaTex.setPrimaries(mod.Primaries.DisplayP3), mod.KtxErrorCode.Success);
    assert.equal(metaTex.getPrimaries(), mod.Primaries.DisplayP3);

    const dfdSize = metaTex.getDfdSize();
    const dfdBytes = metaTex.getDfd();
    assert.ok(dfdSize > 0);
    assert.equal(dfdBytes.length, dfdSize);

    const compInfo = metaTex.getComponentInfo();
    assert.ok(compInfo !== null);
    assert.equal(compInfo.numComponents, 4);
    assert.equal(compInfo.componentSize, 1);

    const kvCount = metaTex.getKVPairCount();
    assert.ok(kvCount >= 2);
    let sawWriter = false;
    for (let i = 0; i < kvCount; ++i) {
        const pair = metaTex.getKVPair(i);
        assert.ok(pair !== null);
        if (pair.key === "KTXwriter") {
            const valStr = new TextDecoder().decode(pair.value).replace(/\0+$/, "");
            assert.equal(valStr, "ris-ktx2-smoke");
            sawWriter = true;
        }
    }
    assert.equal(sawWriter, true);
    assert.equal(metaTex.getKVPair(999), null);

    // Serialize and reload to verify orientation + raw KV data + deferred loadImageData
    assert.equal(metaTex.deflateZstd(3), mod.KtxErrorCode.Success);
    const serialized = metaTex.writeToMemory();
    assert.ok(serialized !== null && serialized.length > 0);

    // Reload with RawKvData flag
    const rawKvTex = mod.Ktx2Texture.createFromMemory(
        serialized,
        mod.TextureCreateFlags.LoadImageData.value | mod.TextureCreateFlags.RawKvData.value
    );
    assert.equal(rawKvTex.isValid(), true);
    assert.ok(rawKvTex.getKVDataLen() > 0);
    assert.equal(rawKvTex.getKVData().length, rawKvTex.getKVDataLen());
    rawKvTex.delete();

    // Reload with NoFlags (deferred loading), verify header, orientation, getDataSizeUncompressed, then loadImageData()
    const deferredTex = mod.Ktx2Texture.createFromMemory(
        serialized,
        mod.TextureCreateFlags.NoFlags.value
    );
    assert.equal(deferredTex.isValid(), true);
    assert.equal(deferredTex.getWidth(), 4);
    assert.equal(deferredTex.getHeight(), 4);
    assert.equal(deferredTex.getOrientation(), "rd");
    assert.equal(deferredTex.getTransferFunction(), mod.TransferFunction.Linear);
    assert.equal(deferredTex.getPrimaries(), mod.Primaries.DisplayP3);
    assert.equal(deferredTex.getDataSizeUncompressed(), pixels.length);
    assert.equal(deferredTex.getData().length, 0);

    assert.equal(deferredTex.loadImageData(), mod.KtxErrorCode.Success);
    const loadedPixels = deferredTex.getData();
    assert.equal(loadedPixels.length, pixels.length);
    for (let i = 0; i < pixels.length; ++i) {
        assert.equal(loadedPixels[i], pixels[i]);
    }
    deferredTex.delete();
    metaTex.delete();
    metaInfo.delete();
}

// 9. New AstcParams (perceptual) & BasisParams (ETC1S/UASTC RDO tuning, preSwizzle, separateRGToRGB_A)
{
    const extInfo = new mod.TextureCreateInfo();
    extInfo.vkFormat = 37; // VK_FORMAT_R8G8B8A8_UNORM
    extInfo.baseWidth = 4;
    extInfo.baseHeight = 4;

    const tAstc = mod.Ktx2Texture.create(extInfo);
    assert.equal(tAstc.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
    const ap = new mod.AstcParams();
    assert.equal(ap.perceptual, false);
    ap.perceptual = true;
    ap.threadCount = 1;
    assert.equal(tAstc.compressAstcEx(ap), mod.KtxErrorCode.Success);
    assert.equal(tAstc.getColorModel(), mod.ColorModel.Astc);
    ap.delete();
    tAstc.delete();

    const tEtc1s = mod.Ktx2Texture.create(extInfo);
    assert.equal(tEtc1s.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
    const bp = new mod.BasisParams();
    bp.compressionLevel = 2;
    bp.maxEndpoints = 64;
    bp.maxSelectors = 64;
    bp.endpointRDOThreshold = 1.5;
    bp.selectorRDOThreshold = 1.75;
    bp.noEndpointRDO = true;
    bp.noSelectorRDO = true;
    bp.separateRGToRGB_A = true;
    bp.threadCount = 1;
    assert.equal(tEtc1s.compressBasisEx(bp), mod.KtxErrorCode.Success);
    assert.equal(tEtc1s.getColorModel(), mod.ColorModel.Etc1s);
    bp.delete();
    tEtc1s.delete();

    const tUastc = mod.Ktx2Texture.create(extInfo);
    assert.equal(tUastc.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.Success);
    assert.equal(tUastc.addKVPairString("KTXswizzle", "rgba"), mod.KtxErrorCode.Success);
    const up = new mod.BasisParams();
    up.uastc = true;
    up.uastcFlags = mod.UastcFlags.LevelFastest.value;
    up.preSwizzle = true;
    up.uastcRDO = true;
    up.uastcRDOQualityScalar = 1.5;
    up.uastcRDODictSize = 1024;
    up.uastcRDOMaxSmoothBlockErrorScale = 10.0;
    up.uastcRDOMaxSmoothBlockStdDev = 18.0;
    up.uastcRDODontFavorSimplerModes = true;
    up.uastcRDONoMultithreading = true;
    up.threadCount = 1;
    assert.equal(tUastc.compressBasisEx(up), mod.KtxErrorCode.Success);
    assert.equal(tUastc.getColorModel(), mod.ColorModel.Uastc);
    up.delete();
    tUastc.delete();
    extInfo.delete();
}
console.log("Embind parity getters, DFD setters, deferred loadImageData, and extended AstcParams/BasisParams passed");

// 10. WebGL upload binding (Node has no WebGL context, so glUpload must fail cleanly)
{
    const glTex = mod.Ktx2Texture.createFromMemory(uastcBytes);
    assert.equal(glTex.isValid(), true);
    assert.equal(typeof glTex.glUpload, "function");
    assert.equal(typeof mod.GL, "object");
    assert.ok(Array.isArray(mod.GL.textures));
    const noContext = glTex.glUpload();
    assert.notEqual(noContext.error, 0);
    assert.equal(noContext.object, null);
    assert.equal(noContext.target, 0);
    assert.equal(noContext.ktxError, mod.KtxErrorCode.InvalidOperation);
    glTex.delete();
    console.log("glUpload is bound; without a WebGL context it reports an error instead of crashing");
}

// 11. WebGPU upload binding (Node has no WebGPU device, so wgpuUpload must fail cleanly)
{
    const wgpuTex = mod.Ktx2Texture.createFromMemory(uastcBytes);
    assert.equal(wgpuTex.isValid(), true);
    assert.equal(typeof wgpuTex.wgpuUpload, "function");
    assert.equal(typeof mod.WebGPU, "object");
    assert.equal(typeof mod.WebGPU.importJsDevice, "function");
    for (const noDevice of [wgpuTex.wgpuUpload(), wgpuTex.wgpuUpload(null), wgpuTex.wgpuUpload(undefined)]) {
        assert.notEqual(noDevice.error, 0);
        assert.equal(noDevice.object, null);
        assert.equal(noDevice.target, "2d");
        assert.equal(noDevice.ktxError, mod.KtxErrorCode.InvalidOperation);
    }
    wgpuTex.delete();
    console.log("wgpuUpload is bound; without a GPUDevice it reports an error instead of crashing");
}

// 12. String helpers, video getters, BasisParams.noSSE and level/face iterators
{
    assert.equal(typeof mod.supercompressionSchemeString(mod.SupercompressionScheme.Zstd), "string");
    assert.ok(mod.supercompressionSchemeString(mod.SupercompressionScheme.Zstd).length > 0);
    assert.notEqual(
        mod.supercompressionSchemeString(mod.SupercompressionScheme.None),
        mod.supercompressionSchemeString(mod.SupercompressionScheme.Zstd));
    assert.ok(mod.transcodeFormatString(mod.TranscodeFormat.BC7_RGBA).length > 0);
    assert.notEqual(
        mod.transcodeFormatString(mod.TranscodeFormat.BC7_RGBA),
        mod.transcodeFormatString(mod.TranscodeFormat.RGBA32));

    const bp = new mod.BasisParams();
    assert.equal(bp.noSSE, false);
    bp.noSSE = true;
    assert.equal(bp.noSSE, true);
    bp.delete();

    const info = new mod.TextureCreateInfo();
    info.vkFormat = VK_FORMAT_R8G8B8A8_UNORM;
    info.baseWidth = 8;
    info.baseHeight = 8;
    info.numLevels = 4;
    const tex = mod.Ktx2Texture.create(info);
    assert.equal(tex.isValid(), true);
    for (let level = 0; level < 4; ++level) {
        const size = 8 >> level;
        assert.equal(tex.setImageFromMemory(level, 0, 0, new Uint8Array(size * size * 4).fill(level + 1)), mod.KtxErrorCode.Success);
    }

    assert.equal(tex.isVideo(), false);
    assert.equal(tex.getDuration(), 0);
    assert.equal(tex.getTimescale(), 0);
    assert.equal(tex.getLoopcount(), 0);

    const levels = [];
    const widths = [];
    let kept = null;
    assert.equal(tex.iterateLevels((mipLevel, face, width, height, depth, pixels) => {
        assert.ok(pixels instanceof Uint8Array);
        assert.equal(face, 0);
        assert.equal(height, width);
        assert.equal(depth, 1);
        assert.equal(pixels.byteLength, width * height * 4);
        assert.equal(pixels[0], mipLevel + 1);
        levels.push(mipLevel);
        widths.push(width);
        if (mipLevel === 0) kept = pixels;
    }), mod.KtxErrorCode.Success);
    // IterateLevels walks from the smallest mip level to the base level.
    assert.deepEqual(levels, [3, 2, 1, 0]);
    assert.deepEqual(widths, [1, 2, 4, 8]);
    // The pixels are a copy that stays valid after the callback returns.
    assert.equal(kept.byteLength, 8 * 8 * 4);
    assert.equal(kept[0], 1);

    const faces = [];
    assert.equal(tex.iterateLevelFaces((mipLevel) => {
        faces.push(mipLevel);
        return null;
    }), mod.KtxErrorCode.Success);
    assert.deepEqual(faces, [0, 1, 2, 3]);

    let earlyCalls = 0;
    assert.equal(tex.iterateLevels(() => {
        ++earlyCalls;
        return mod.KtxErrorCode.InvalidOperation;
    }), mod.KtxErrorCode.InvalidOperation);
    assert.equal(earlyCalls, 1);

    assert.equal(tex.iterateLevels(null), mod.KtxErrorCode.InvalidValue);
    assert.equal(tex.iterateLevelFaces(undefined), mod.KtxErrorCode.InvalidValue);

    // Deferred load: created with NoFlags, so iterateLoadLevelFaces streams the levels.
    const bytes = tex.writeToMemory();
    assert.ok(bytes instanceof Uint8Array);
    const deferred = mod.Ktx2Texture.createFromMemory(bytes, mod.TextureCreateFlags.NoFlags.value);
    assert.equal(deferred.isValid(), true);
    const loaded = [];
    assert.equal(deferred.iterateLoadLevelFaces((mipLevel, face, width, height, depth, pixels) => {
        assert.equal(pixels.byteLength, width * height * 4);
        assert.equal(pixels[0], mipLevel + 1);
        loaded.push(mipLevel);
    }), mod.KtxErrorCode.Success);
    assert.deepEqual(loaded, [3, 2, 1, 0]);
    deferred.delete();

    const deferredStop = mod.Ktx2Texture.createFromMemory(bytes, mod.TextureCreateFlags.NoFlags.value);
    let stopCalls = 0;
    assert.equal(deferredStop.iterateLoadLevelFaces(() => {
        ++stopCalls;
        return mod.KtxErrorCode.InvalidOperation;
    }), mod.KtxErrorCode.InvalidOperation);
    assert.equal(stopCalls, 1);
    deferredStop.delete();

    tex.delete();
    info.delete();
    console.log("String helpers, video getters, BasisParams.noSSE and level/face iterators passed");
}

console.log("ALL WASM SMOKE TESTS PASSED!");
