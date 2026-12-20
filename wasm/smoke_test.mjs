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
const mod = await createRisKtx2Module({ wasmBinary: readFileSync(wasmPath) });

const VK_FORMAT_R5G6B5_UNORM_PACK16 = 4;
const VK_FORMAT_R8G8B8A8_UNORM = 37;

// 1. Free functions & logging
assert.equal(typeof mod.errorString(mod.KtxErrorCode.SUCCESS), "string");
assert.ok(mod.errorString(mod.KtxErrorCode.SUCCESS).length > 0);
assert.equal(mod.isLoggingEnabled(), false);

// 2. Load real BasisU UASTC file from test_files/ with OR-ed uint32_t create flags
const uastcBytes = new Uint8Array(readFileSync(resolve(repoRoot, "test_files/test_basis_uastc.ktx2")));
const loadFlags = mod.TextureCreateFlags.LOAD_IMAGE_DATA.value | mod.TextureCreateFlags.SKIP_KV_DATA.value;
const uastcTex = mod.Ktx2Texture.createFromMemory(uastcBytes, loadFlags);
assert.equal(uastcTex.isValid(), true);
assert.equal(uastcTex.getLastError(), mod.KtxErrorCode.SUCCESS);
assert.ok(uastcTex.getWidth() > 0 && uastcTex.getHeight() > 0);
assert.equal(uastcTex.getDepth(), 1);
assert.equal(uastcTex.getNumLayers(), 1);
assert.equal(uastcTex.getNumFaces(), 1);
assert.equal(uastcTex.getColorModel(), mod.ColorModel.UASTC);
assert.equal(uastcTex.needsTranscoding(), true);
assert.ok(uastcTex.getDataSize() > 0);
const rawData = uastcTex.getData();
assert.ok(rawData instanceof Uint8Array);
assert.equal(rawData.byteLength, uastcTex.getDataSize());
const offsetRes = uastcTex.getImageOffset(0, 0, 0);
assert.equal(offsetRes.error, mod.KtxErrorCode.SUCCESS);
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
assert.equal(bc7Copy.getLastError(), mod.KtxErrorCode.SUCCESS);

assert.equal(uastcTex.transcodeBasis(mod.TranscodeFormat.RGBA32), mod.KtxErrorCode.SUCCESS);
assert.equal(uastcTex.needsTranscoding(), false);
assert.equal(uastcTex.getVkFormat(), VK_FORMAT_R8G8B8A8_UNORM);
console.log(`Transcoded to RGBA32: vkFormat=${uastcTex.getVkFormat()}, dataSize=${uastcTex.getDataSize()}`);

const transcodeBitmask =
    mod.TranscodeFlags.HIGH_QUALITY.value | mod.TranscodeFlags.TRANSCODE_ALPHA_DATA_TO_OPAQUE_FORMATS.value;
assert.equal(bc7Copy.transcodeBasis(mod.TranscodeFormat.BC7_RGBA, transcodeBitmask), mod.KtxErrorCode.SUCCESS);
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
assert.equal(created.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);

const img0 = created.getImage(0, 0, 0);
assert.ok(img0 instanceof Uint8Array);
assert.equal(img0.byteLength, 64);
assert.deepEqual(Array.from(img0.slice(0, 4)), [255, 128, 64, 255]);
assert.equal(created.getImage(99, 0, 0), null);

// KV metadata: string + raw bytes + findValue + deleteKVPair
assert.equal(created.addKVPairString("KTXwriter", "ris-ktx2-wasm"), mod.KtxErrorCode.SUCCESS);
const writerBytes = created.findValue("KTXwriter");
assert.ok(writerBytes instanceof Uint8Array);
const writerStr = new TextDecoder().decode(writerBytes).replace(/\0+$/, "");
assert.equal(writerStr, "ris-ktx2-wasm");

const customBytes = new Uint8Array([1, 2, 3, 4]);
assert.equal(created.addKVPair("customBin", customBytes), mod.KtxErrorCode.SUCCESS);
const foundBin = created.findValue("customBin");
assert.ok(foundBin instanceof Uint8Array);
assert.deepEqual(Array.from(foundBin), [1, 2, 3, 4]);

assert.equal(created.deleteKVPair("customBin"), mod.KtxErrorCode.SUCCESS);
assert.equal(created.findValue("customBin"), null);

// convertCompact() returning Ktx2Texture directly (VK_FORMAT_R5G6B5_UNORM_PACK16 = 4)
const compact = created.convertCompact(VK_FORMAT_R5G6B5_UNORM_PACK16);
assert.equal(compact.isValid(), true);
assert.equal(compact.getLastError(), mod.KtxErrorCode.SUCCESS);
assert.equal(compact.getVkFormat(), VK_FORMAT_R5G6B5_UNORM_PACK16);
assert.equal(compact.getElementSize(), 2);
assert.equal(compact.getDataSize(), 4 * 4 * 2);
compact.delete();

// Error-returning createCopy() on invalid texture
const emptyTex = new mod.Ktx2Texture();
const failedCopy = emptyTex.createCopy();
assert.equal(failedCopy.isValid(), false);
assert.equal(failedCopy.getLastError(), mod.KtxErrorCode.INVALID_VALUE);
emptyTex.delete();
failedCopy.delete();

assert.equal(created.deflateZstd(3), mod.KtxErrorCode.SUCCESS);
assert.equal(created.getSupercompressionScheme(), mod.SupercompressionScheme.ZSTD);

const serialized = created.writeToMemory();
assert.ok(serialized instanceof Uint8Array);
assert.ok(serialized.byteLength > 0);
console.log(`Serialized 4x4 Zstd KTX2 to ${serialized.byteLength} bytes`);

const headerOnly = mod.Ktx2Texture.createFromMemory(serialized, mod.TextureCreateFlags.NO_FLAGS.value);
assert.equal(headerOnly.isValid(), true);
assert.equal(headerOnly.getSupercompressionScheme(), mod.SupercompressionScheme.ZSTD);
headerOnly.delete();

const reloaded = mod.Ktx2Texture.createFromMemory(serialized, mod.TextureCreateFlags.LOAD_IMAGE_DATA.value);
assert.equal(reloaded.isValid(), true);
assert.equal(reloaded.getWidth(), 4);
assert.equal(reloaded.getHeight(), 4);
assert.equal(reloaded.getVkFormat(), VK_FORMAT_R8G8B8A8_UNORM);
assert.deepEqual(Array.from(reloaded.getData().slice(0, 4)), [255, 128, 64, 255]);

// 5. ASTC compression via AstcParams (single-threaded for WASM), decodeAstc, and reset()
const astcSrc = mod.Ktx2Texture.create(info);
assert.equal(astcSrc.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
const astcParams = new mod.AstcParams();
assert.equal(mod.AstcEncoderMode.DEFAULT.value, 0);
assert.equal(mod.AstcEncoderMode.LDR.value, 1);
assert.equal(mod.AstcEncoderMode.HDR.value, 2);
assert.equal(mod.AstcEncoderMode.MAX.value, 2);
assert.equal(astcParams.mode, mod.AstcEncoderMode.DEFAULT);
astcParams.mode = mod.AstcEncoderMode.LDR;
assert.equal(astcParams.mode, mod.AstcEncoderMode.LDR);
astcParams.mode = mod.AstcEncoderMode.DEFAULT;
astcParams.threadCount = 1;
assert.equal(astcSrc.compressAstcEx(astcParams), mod.KtxErrorCode.SUCCESS);
assert.equal(astcSrc.getColorModel(), mod.ColorModel.ASTC);
assert.equal(astcSrc.decodeAstc(), mod.KtxErrorCode.SUCCESS);
astcSrc.reset();
assert.equal(astcSrc.isValid(), false);

// 6. BasisParams + compressBasisEx (ETC1S and UASTC with threadCount = 1)
const etc1sTex = mod.Ktx2Texture.create(info);
assert.equal(etc1sTex.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
const etc1sParams = new mod.BasisParams();
etc1sParams.compressionLevel = 2;
etc1sParams.qualityLevel = 128;
etc1sParams.threadCount = 1;
assert.equal(etc1sTex.compressBasisEx(etc1sParams), mod.KtxErrorCode.SUCCESS);
assert.equal(etc1sTex.needsTranscoding(), true);
assert.equal(etc1sTex.getColorModel(), mod.ColorModel.ETC1S);
etc1sParams.delete();
etc1sTex.delete();

const uastcEncTex = mod.Ktx2Texture.create(info);
assert.equal(uastcEncTex.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
const uastcParams = new mod.BasisParams();
uastcParams.uastc = true;
uastcParams.uastcFlags = mod.UastcFlags.LEVEL_FASTEST.value | mod.UastcFlags.FAVOR_UASTC_ERROR.value;
uastcParams.threadCount = 1;
assert.equal(uastcEncTex.compressBasisEx(uastcParams), mod.KtxErrorCode.SUCCESS);
assert.equal(uastcEncTex.needsTranscoding(), true);
assert.equal(uastcEncTex.getColorModel(), mod.ColorModel.UASTC);
uastcParams.delete();
uastcEncTex.delete();

// 7. threadCount = 8 is clamped to 1 on the single-threaded WASM build (no abort)
for (const uastc of [false, true]) {
    const t = mod.Ktx2Texture.create(info);
    assert.equal(t.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
    const bp = new mod.BasisParams();
    bp.uastc = uastc;
    if (!uastc) { bp.compressionLevel = 2; bp.qualityLevel = 128; }
    bp.threadCount = 8;
    assert.equal(t.compressBasisEx(bp), mod.KtxErrorCode.SUCCESS);
    assert.equal(t.getColorModel(), uastc ? mod.ColorModel.UASTC : mod.ColorModel.ETC1S);
    bp.delete();
    t.delete();
}
{
    const t = mod.Ktx2Texture.create(info);
    assert.equal(t.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
    const ap = new mod.AstcParams();
    ap.threadCount = 8;
    assert.equal(t.compressAstcEx(ap), mod.KtxErrorCode.SUCCESS);
    assert.equal(t.getColorModel(), mod.ColorModel.ASTC);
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
    assert.equal(metaTex.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
    assert.equal(metaTex.addKVPairString("KTXorientation", "rd"), mod.KtxErrorCode.SUCCESS);
    assert.equal(metaTex.addKVPairString("KTXwriter", "ris-ktx2-smoke"), mod.KtxErrorCode.SUCCESS);

    // DFD setters & getters (libktx forbids SRGB on non-SRGB VkFormat)
    assert.equal(metaTex.setTransferFunction(mod.TransferFunction.SRGB), mod.KtxErrorCode.INVALID_OPERATION);
    assert.equal(metaTex.setTransferFunction(mod.TransferFunction.ITU), mod.KtxErrorCode.SUCCESS);
    assert.equal(metaTex.getTransferFunction().value, mod.TransferFunction.ITU.value);
    assert.equal(metaTex.setTransferFunction(mod.TransferFunction.LINEAR), mod.KtxErrorCode.SUCCESS);
    assert.equal(metaTex.getTransferFunction(), mod.TransferFunction.LINEAR);
    assert.equal(metaTex.setPrimaries(mod.Primaries.DISPLAY_P3), mod.KtxErrorCode.SUCCESS);
    assert.equal(metaTex.getPrimaries(), mod.Primaries.DISPLAY_P3);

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
    assert.equal(metaTex.deflateZstd(3), mod.KtxErrorCode.SUCCESS);
    const serialized = metaTex.writeToMemory();
    assert.ok(serialized !== null && serialized.length > 0);

    // Reload with RawKvData flag
    const rawKvTex = mod.Ktx2Texture.createFromMemory(
        serialized,
        mod.TextureCreateFlags.LOAD_IMAGE_DATA.value | mod.TextureCreateFlags.RAW_KV_DATA.value
    );
    assert.equal(rawKvTex.isValid(), true);
    assert.ok(rawKvTex.getKVDataLen() > 0);
    assert.equal(rawKvTex.getKVData().length, rawKvTex.getKVDataLen());
    rawKvTex.delete();

    // Reload with NoFlags (deferred loading), verify header, orientation, getDataSizeUncompressed, then loadImageData()
    const deferredTex = mod.Ktx2Texture.createFromMemory(
        serialized,
        mod.TextureCreateFlags.NO_FLAGS.value
    );
    assert.equal(deferredTex.isValid(), true);
    assert.equal(deferredTex.getWidth(), 4);
    assert.equal(deferredTex.getHeight(), 4);
    assert.equal(deferredTex.getOrientation(), "rd");
    assert.equal(deferredTex.getTransferFunction(), mod.TransferFunction.LINEAR);
    assert.equal(deferredTex.getPrimaries(), mod.Primaries.DISPLAY_P3);
    assert.equal(deferredTex.getDataSizeUncompressed(), pixels.length);
    assert.equal(deferredTex.getData().length, 0);

    assert.equal(deferredTex.loadImageData(), mod.KtxErrorCode.SUCCESS);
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
    assert.equal(tAstc.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
    const ap = new mod.AstcParams();
    assert.equal(ap.perceptual, false);
    ap.perceptual = true;
    ap.threadCount = 1;
    assert.equal(tAstc.compressAstcEx(ap), mod.KtxErrorCode.SUCCESS);
    assert.equal(tAstc.getColorModel(), mod.ColorModel.ASTC);
    ap.delete();
    tAstc.delete();

    const tEtc1s = mod.Ktx2Texture.create(extInfo);
    assert.equal(tEtc1s.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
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
    assert.equal(tEtc1s.compressBasisEx(bp), mod.KtxErrorCode.SUCCESS);
    assert.equal(tEtc1s.getColorModel(), mod.ColorModel.ETC1S);
    bp.delete();
    tEtc1s.delete();

    const tUastc = mod.Ktx2Texture.create(extInfo);
    assert.equal(tUastc.setImageFromMemory(0, 0, 0, pixels), mod.KtxErrorCode.SUCCESS);
    assert.equal(tUastc.addKVPairString("KTXswizzle", "rgba"), mod.KtxErrorCode.SUCCESS);
    const up = new mod.BasisParams();
    up.uastc = true;
    up.uastcFlags = mod.UastcFlags.LEVEL_FASTEST.value;
    up.preSwizzle = true;
    up.uastcRDO = true;
    up.uastcRDOQualityScalar = 1.5;
    up.uastcRDODictSize = 1024;
    up.uastcRDOMaxSmoothBlockErrorScale = 10.0;
    up.uastcRDOMaxSmoothBlockStdDev = 18.0;
    up.uastcRDODontFavorSimplerModes = true;
    up.uastcRDONoMultithreading = true;
    up.threadCount = 1;
    assert.equal(tUastc.compressBasisEx(up), mod.KtxErrorCode.SUCCESS);
    assert.equal(tUastc.getColorModel(), mod.ColorModel.UASTC);
    up.delete();
    tUastc.delete();
    extInfo.delete();
}
console.log("Embind parity getters, DFD setters, deferred loadImageData, and extended AstcParams/BasisParams passed");

console.log("ALL WASM SMOKE TESTS PASSED!");
