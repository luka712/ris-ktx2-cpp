// examples/imgui_properties/main.cpp
// Opens a KTX2 file and shows its properties with Dear ImGui (SDL3 + OpenGL 3.3 core).
// Usage: imgui_properties [file.ktx2]
// Drop a .ktx2 file onto the window, or use File > Open, to inspect another file.

#include "ris_ktx.hpp"

#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>
#include <glad/glad.h>
#include <SDL3/SDL.h>

#include <cctype>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{

struct Viewer
{
	std::string path;
	ktxTexture2* header = nullptr;  // Loaded without image data so the file's supercompression is still visible.
	ktxTexture2* image = nullptr;   // Loaded with image data; kept in the file's original format for the property tables.
	ktxTexture2* preview = nullptr; // Copy of image, transcoded or decoded only for the OpenGL preview.
	std::string loadError;
	std::string previewNote;
	GLuint glTexture = 0;
	GLenum glTarget = 0;
	int previewMip = 0;
	bool glReady = false;
	char pathBuffer[1024] = {};
};

std::string g_pendingPath;

const char* yesNo(uint32_t value)
{
	return value ? "yes" : "no";
}

void formatBytes(char* out, size_t outSize, size_t bytes)
{
	if (bytes >= 1024 * 1024)
		std::snprintf(out, outSize, "%zu bytes (%.2f MiB)", bytes, bytes / (1024.0 * 1024.0));
	else if (bytes >= 1024)
		std::snprintf(out, outSize, "%zu bytes (%.2f KiB)", bytes, bytes / 1024.0);
	else
		std::snprintf(out, outSize, "%zu bytes", bytes);
}

const char* vkFormatName(VkFormat format)
{
	switch (format)
	{
	case VK_FORMAT_UNDEFINED: return "VK_FORMAT_UNDEFINED";
	case VK_FORMAT_R8_UNORM: return "VK_FORMAT_R8_UNORM";
	case VK_FORMAT_R8_SRGB: return "VK_FORMAT_R8_SRGB";
	case VK_FORMAT_R8G8_UNORM: return "VK_FORMAT_R8G8_UNORM";
	case VK_FORMAT_R8G8_SRGB: return "VK_FORMAT_R8G8_SRGB";
	case VK_FORMAT_R8G8B8_UNORM: return "VK_FORMAT_R8G8B8_UNORM";
	case VK_FORMAT_R8G8B8_SRGB: return "VK_FORMAT_R8G8B8_SRGB";
	case VK_FORMAT_B8G8R8_UNORM: return "VK_FORMAT_B8G8R8_UNORM";
	case VK_FORMAT_B8G8R8_SRGB: return "VK_FORMAT_B8G8R8_SRGB";
	case VK_FORMAT_R8G8B8A8_UNORM: return "VK_FORMAT_R8G8B8A8_UNORM";
	case VK_FORMAT_R8G8B8A8_SRGB: return "VK_FORMAT_R8G8B8A8_SRGB";
	case VK_FORMAT_B8G8R8A8_UNORM: return "VK_FORMAT_B8G8R8A8_UNORM";
	case VK_FORMAT_B8G8R8A8_SRGB: return "VK_FORMAT_B8G8R8A8_SRGB";
	case VK_FORMAT_A8B8G8R8_UNORM_PACK32: return "VK_FORMAT_A8B8G8R8_UNORM_PACK32";
	case VK_FORMAT_A8B8G8R8_SRGB_PACK32: return "VK_FORMAT_A8B8G8R8_SRGB_PACK32";
	case VK_FORMAT_R16_UNORM: return "VK_FORMAT_R16_UNORM";
	case VK_FORMAT_R16_SFLOAT: return "VK_FORMAT_R16_SFLOAT";
	case VK_FORMAT_R16G16_SFLOAT: return "VK_FORMAT_R16G16_SFLOAT";
	case VK_FORMAT_R16G16B16A16_SFLOAT: return "VK_FORMAT_R16G16B16A16_SFLOAT";
	case VK_FORMAT_R32_SFLOAT: return "VK_FORMAT_R32_SFLOAT";
	case VK_FORMAT_R32G32B32A32_SFLOAT: return "VK_FORMAT_R32G32B32A32_SFLOAT";
	case VK_FORMAT_BC1_RGB_UNORM_BLOCK: return "VK_FORMAT_BC1_RGB_UNORM_BLOCK";
	case VK_FORMAT_BC1_RGB_SRGB_BLOCK: return "VK_FORMAT_BC1_RGB_SRGB_BLOCK";
	case VK_FORMAT_BC1_RGBA_UNORM_BLOCK: return "VK_FORMAT_BC1_RGBA_UNORM_BLOCK";
	case VK_FORMAT_BC1_RGBA_SRGB_BLOCK: return "VK_FORMAT_BC1_RGBA_SRGB_BLOCK";
	case VK_FORMAT_BC2_UNORM_BLOCK: return "VK_FORMAT_BC2_UNORM_BLOCK";
	case VK_FORMAT_BC2_SRGB_BLOCK: return "VK_FORMAT_BC2_SRGB_BLOCK";
	case VK_FORMAT_BC3_UNORM_BLOCK: return "VK_FORMAT_BC3_UNORM_BLOCK";
	case VK_FORMAT_BC3_SRGB_BLOCK: return "VK_FORMAT_BC3_SRGB_BLOCK";
	case VK_FORMAT_BC4_UNORM_BLOCK: return "VK_FORMAT_BC4_UNORM_BLOCK";
	case VK_FORMAT_BC4_SNORM_BLOCK: return "VK_FORMAT_BC4_SNORM_BLOCK";
	case VK_FORMAT_BC5_UNORM_BLOCK: return "VK_FORMAT_BC5_UNORM_BLOCK";
	case VK_FORMAT_BC5_SNORM_BLOCK: return "VK_FORMAT_BC5_SNORM_BLOCK";
	case VK_FORMAT_BC6H_UFLOAT_BLOCK: return "VK_FORMAT_BC6H_UFLOAT_BLOCK";
	case VK_FORMAT_BC6H_SFLOAT_BLOCK: return "VK_FORMAT_BC6H_SFLOAT_BLOCK";
	case VK_FORMAT_BC7_UNORM_BLOCK: return "VK_FORMAT_BC7_UNORM_BLOCK";
	case VK_FORMAT_BC7_SRGB_BLOCK: return "VK_FORMAT_BC7_SRGB_BLOCK";
	case VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK: return "VK_FORMAT_ETC2_R8G8B8_UNORM_BLOCK";
	case VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK: return "VK_FORMAT_ETC2_R8G8B8_SRGB_BLOCK";
	case VK_FORMAT_ETC2_R8G8B8A1_UNORM_BLOCK: return "VK_FORMAT_ETC2_R8G8B8A1_UNORM_BLOCK";
	case VK_FORMAT_ETC2_R8G8B8A1_SRGB_BLOCK: return "VK_FORMAT_ETC2_R8G8B8A1_SRGB_BLOCK";
	case VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK: return "VK_FORMAT_ETC2_R8G8B8A8_UNORM_BLOCK";
	case VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK: return "VK_FORMAT_ETC2_R8G8B8A8_SRGB_BLOCK";
	case VK_FORMAT_EAC_R11_UNORM_BLOCK: return "VK_FORMAT_EAC_R11_UNORM_BLOCK";
	case VK_FORMAT_EAC_R11G11_UNORM_BLOCK: return "VK_FORMAT_EAC_R11G11_UNORM_BLOCK";
	case VK_FORMAT_ASTC_4x4_UNORM_BLOCK: return "VK_FORMAT_ASTC_4x4_UNORM_BLOCK";
	case VK_FORMAT_ASTC_4x4_SRGB_BLOCK: return "VK_FORMAT_ASTC_4x4_SRGB_BLOCK";
	case VK_FORMAT_ASTC_5x5_UNORM_BLOCK: return "VK_FORMAT_ASTC_5x5_UNORM_BLOCK";
	case VK_FORMAT_ASTC_6x6_UNORM_BLOCK: return "VK_FORMAT_ASTC_6x6_UNORM_BLOCK";
	case VK_FORMAT_ASTC_8x8_UNORM_BLOCK: return "VK_FORMAT_ASTC_8x8_UNORM_BLOCK";
	default: return nullptr;
	}
}

const char* supercompressionName(ktxSupercmpScheme scheme)
{
	switch (scheme)
	{
	case KTX_SS_NONE: return "KTX_SS_NONE";
	case KTX_SS_BASIS_LZ: return "KTX_SS_BASIS_LZ";
	case KTX_SS_ZSTD: return "KTX_SS_ZSTD";
	case KTX_SS_ZLIB: return "KTX_SS_ZLIB";
	default: return "unknown";
	}
}

const char* colorModelName(khr_df_model_e model)
{
	switch (model)
	{
	case KHR_DF_MODEL_UNSPECIFIED: return "UNSPECIFIED";
	case KHR_DF_MODEL_RGBSDA: return "RGBSDA";
	case KHR_DF_MODEL_YUVSDA: return "YUVSDA";
	case KHR_DF_MODEL_YIQSDA: return "YIQSDA";
	case KHR_DF_MODEL_LABSDA: return "LABSDA";
	case KHR_DF_MODEL_CMYKA: return "CMYKA";
	case KHR_DF_MODEL_XYZW: return "XYZW";
	case KHR_DF_MODEL_HSVA_ANG: return "HSVA_ANG";
	case KHR_DF_MODEL_HSLA_ANG: return "HSLA_ANG";
	case KHR_DF_MODEL_HSVA_HEX: return "HSVA_HEX";
	case KHR_DF_MODEL_HSLA_HEX: return "HSLA_HEX";
	case KHR_DF_MODEL_YCGCOA: return "YCGCOA";
	case KHR_DF_MODEL_BC1A: return "BC1A";
	case KHR_DF_MODEL_BC2: return "BC2";
	case KHR_DF_MODEL_BC3: return "BC3";
	case KHR_DF_MODEL_BC4: return "BC4";
	case KHR_DF_MODEL_BC5: return "BC5";
	case KHR_DF_MODEL_BC6H: return "BC6H";
	case KHR_DF_MODEL_BC7: return "BC7";
	case KHR_DF_MODEL_ETC1: return "ETC1";
	case KHR_DF_MODEL_ETC2: return "ETC2";
	case KHR_DF_MODEL_ASTC: return "ASTC";
	case KHR_DF_MODEL_ETC1S: return "ETC1S";
	case KHR_DF_MODEL_UASTC: return "UASTC";
	default: return "other";
	}
}

const char* transferName(khr_df_transfer_e transfer)
{
	switch (transfer)
	{
	case KHR_DF_TRANSFER_UNSPECIFIED: return "UNSPECIFIED";
	case KHR_DF_TRANSFER_LINEAR: return "LINEAR";
	case KHR_DF_TRANSFER_SRGB: return "SRGB";
	case KHR_DF_TRANSFER_ITU: return "ITU";
	case KHR_DF_TRANSFER_NTSC: return "NTSC";
	case KHR_DF_TRANSFER_SLOG: return "SLOG";
	case KHR_DF_TRANSFER_SLOG2: return "SLOG2";
	default: return "other";
	}
}

const char* primariesName(khr_df_primaries_e primaries)
{
	switch (primaries)
	{
	case KHR_DF_PRIMARIES_UNSPECIFIED: return "UNSPECIFIED";
	case KHR_DF_PRIMARIES_BT709: return "BT709";
	case KHR_DF_PRIMARIES_BT601_EBU: return "BT601_EBU";
	case KHR_DF_PRIMARIES_BT601_SMPTE: return "BT601_SMPTE";
	case KHR_DF_PRIMARIES_BT2020: return "BT2020";
	case KHR_DF_PRIMARIES_CIEXYZ: return "CIEXYZ";
	case KHR_DF_PRIMARIES_ACES: return "ACES";
	default: return "other";
	}
}

const char* orientationXName(ktxOrientationX value)
{
	if (value == KTX_ORIENT_X_LEFT) return "left";
	if (value == KTX_ORIENT_X_RIGHT) return "right";
	return "unset";
}

const char* orientationYName(ktxOrientationY value)
{
	if (value == KTX_ORIENT_Y_UP) return "up";
	if (value == KTX_ORIENT_Y_DOWN) return "down";
	return "unset";
}

const char* orientationZName(ktxOrientationZ value)
{
	if (value == KTX_ORIENT_Z_IN) return "in";
	if (value == KTX_ORIENT_Z_OUT) return "out";
	return "unset";
}

bool looksLikeText(const void* value, uint32_t valueLen)
{
	if (value == nullptr || valueLen == 0) return false;
	const auto* bytes = static_cast<const unsigned char*>(value);
	const uint32_t len = (bytes[valueLen - 1] == 0) ? valueLen - 1 : valueLen;
	if (len == 0) return true;
	for (uint32_t i = 0; i < len; ++i)
	{
		const unsigned char c = bytes[i];
		if (c == '\n' || c == '\r' || c == '\t') continue;
		if (!std::isprint(c)) return false;
	}
	return true;
}

std::string kvValueText(const void* value, uint32_t valueLen)
{
	if (value == nullptr || valueLen == 0) return "(empty)";
	if (looksLikeText(value, valueLen))
	{
		const char* bytes = static_cast<const char*>(value);
		const uint32_t len = (valueLen > 0 && bytes[valueLen - 1] == '\0') ? valueLen - 1 : valueLen;
		return std::string(bytes, len);
	}

	const auto* bytes = static_cast<const unsigned char*>(value);
	const uint32_t shown = valueLen > 32 ? 32 : valueLen;
	std::string hex;
	hex.reserve(shown * 3 + 16);
	char tmp[8];
	for (uint32_t i = 0; i < shown; ++i)
	{
		std::snprintf(tmp, sizeof(tmp), "%s%02x", i == 0 ? "" : " ", bytes[i]);
		hex += tmp;
	}
	if (valueLen > shown) hex += " ...";
	char prefix[32];
	std::snprintf(prefix, sizeof(prefix), "(%u bytes) ", valueLen);
	return std::string(prefix) + hex;
}

void propertyRow(const char* name, const char* fmt, ...)
{
	ImGui::TableNextRow();
	ImGui::TableSetColumnIndex(0);
	ImGui::TextUnformatted(name);
	ImGui::TableSetColumnIndex(1);
	va_list args;
	va_start(args, fmt);
	ImGui::TextV(fmt, args);
	va_end(args);
}

bool beginPropertyTable(const char* id)
{
	const ImGuiTableFlags flags = ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp;
	if (!ImGui::BeginTable(id, 2, flags)) return false;
	ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, 220.0f);
	ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
	return true;
}

void destroyGlTexture(Viewer* viewer)
{
	if (viewer->glTexture != 0)
	{
		glDeleteTextures(1, &viewer->glTexture);
		viewer->glTexture = 0;
		viewer->glTarget = 0;
	}
}

void unload(Viewer* viewer)
{
	destroyGlTexture(viewer);
	if (viewer->preview)
	{
		ris_ktxTexture2_Destroy(viewer->preview);
		viewer->preview = nullptr;
	}
	if (viewer->image)
	{
		ris_ktxTexture2_Destroy(viewer->image);
		viewer->image = nullptr;
	}
	if (viewer->header)
	{
		ris_ktxTexture2_Destroy(viewer->header);
		viewer->header = nullptr;
	}
	viewer->loadError.clear();
	viewer->previewNote.clear();
	viewer->previewMip = 0;
}

bool isAstcFormat(VkFormat format)
{
	return format >= VK_FORMAT_ASTC_4x4_UNORM_BLOCK && format <= VK_FORMAT_ASTC_12x12_SRGB_BLOCK;
}

void uploadPreview(Viewer* viewer)
{
	destroyGlTexture(viewer);
	viewer->previewNote.clear();
	if (viewer->preview)
	{
		ris_ktxTexture2_Destroy(viewer->preview);
		viewer->preview = nullptr;
	}
	if (!viewer->glReady || viewer->image == nullptr) return;

	KTX_error_code result = ris_ktxTexture2_CreateCopy(viewer->image, &viewer->preview);
	if (result != KTX_SUCCESS || viewer->preview == nullptr)
	{
		viewer->previewNote = std::string("Preview unavailable: copy failed (") + ris_ktxErrorString(result) + ").";
		return;
	}

	ktxTexture2* preview = viewer->preview;
	if (ris_ktxTexture2_NeedsTranscoding(preview))
	{
		result = ris_ktxTexture2_TranscodeBasis(preview, KTX_TTF_RGBA32, 0);
		if (result != KTX_SUCCESS)
		{
			viewer->previewNote = std::string("Preview unavailable: Basis transcode failed (") + ris_ktxErrorString(result) + ").";
			return;
		}
		viewer->previewNote = "Preview transcoded Basis Universal data to RGBA8.";
	}
	else if (isAstcFormat(ris_ktxTexture2_GetVkFormat(preview)))
	{
		result = ris_ktxTexture2_DecodeAstc(preview);
		if (result != KTX_SUCCESS)
		{
			viewer->previewNote = std::string("Preview unavailable: ASTC decode failed (") + ris_ktxErrorString(result) + ").";
			return;
		}
		viewer->previewNote = "Preview decoded ASTC data to RGBA8.";
	}

	if (ris_ktxTexture2_GetNumDimensions(preview) != 2)
	{
		viewer->previewNote = "Preview is shown for 2D textures only.";
		return;
	}

	GLenum glError = 0;
	result = ris_ktxTexture2_GLUpload(preview, &viewer->glTexture, &viewer->glTarget, &glError);
	if (result != KTX_SUCCESS)
	{
		char buffer[160];
		std::snprintf(buffer, sizeof(buffer), "Preview upload failed: %s (GL error 0x%x).", ris_ktxErrorString(result), glError);
		viewer->previewNote = buffer;
		viewer->glTexture = 0;
		return;
	}

	glBindTexture(viewer->glTarget, viewer->glTexture);
	glTexParameteri(viewer->glTarget, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(viewer->glTarget, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(viewer->glTarget, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(viewer->glTarget, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void loadFile(Viewer* viewer, const char* path)
{
	unload(viewer);
	viewer->path = path ? path : "";
	std::snprintf(viewer->pathBuffer, sizeof(viewer->pathBuffer), "%s", viewer->path.c_str());
	if (viewer->path.empty())
	{
		viewer->loadError = "No file path given.";
		return;
	}

	KTX_error_code result = ris_ktxTexture2_CreateFromNamedFile(viewer->path.c_str(), KTX_TEXTURE_CREATE_NO_FLAGS, &viewer->header);
	if (result != KTX_SUCCESS)
	{
		viewer->loadError = std::string("Failed to read header: ") + ris_ktxErrorString(result);
		return;
	}

	result = ris_ktxTexture2_CreateFromNamedFile(viewer->path.c_str(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &viewer->image);
	if (result != KTX_SUCCESS)
	{
		viewer->loadError = std::string("Failed to load image data: ") + ris_ktxErrorString(result);
		return;
	}

	uploadPreview(viewer);
}

void SDLCALL onFileDialog(void* userdata, const char* const* filelist, int)
{
	(void)userdata;
	if (filelist == nullptr)
	{
		std::fprintf(stderr, "File dialog failed: %s\n", SDL_GetError());
		return;
	}
	if (filelist[0] != nullptr) g_pendingPath = filelist[0];
}

void openFileDialog(SDL_Window* window)
{
	static const SDL_DialogFileFilter filters[] = {
		{"KTX2 textures", "ktx2"},
		{"All files", "*"},
	};
	SDL_ShowOpenFileDialog(onFileDialog, nullptr, window, filters, 2, nullptr, false);
}

void drawMenu(SDL_Window* window, Viewer* viewer, bool* running)
{
	if (!ImGui::BeginMainMenuBar()) return;
	if (ImGui::BeginMenu("File"))
	{
		if (ImGui::MenuItem("Open...", "Ctrl+O")) openFileDialog(window);
		if (ImGui::MenuItem("Reload", "F5", false, !viewer->path.empty())) loadFile(viewer, viewer->path.c_str());
		ImGui::Separator();
		if (ImGui::MenuItem("Quit", "Esc")) *running = false;
		ImGui::EndMenu();
	}
	ImGui::EndMainMenuBar();
}

void drawFileBar(SDL_Window* window, Viewer* viewer)
{
	ImGui::SetNextItemWidth(-180.0f);
	const bool submitted = ImGui::InputText("##path", viewer->pathBuffer, sizeof(viewer->pathBuffer), ImGuiInputTextFlags_EnterReturnsTrue);
	ImGui::SameLine();
	if (ImGui::Button("Load") || submitted) loadFile(viewer, viewer->pathBuffer);
	ImGui::SameLine();
	if (ImGui::Button("Browse...")) openFileDialog(window);
	if (!viewer->loadError.empty())
		ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.4f, 1.0f), "%s", viewer->loadError.c_str());
}

void drawGeometry(ktxTexture2* texture)
{
	if (!ImGui::CollapsingHeader("Geometry", ImGuiTreeNodeFlags_DefaultOpen)) return;
	if (!beginPropertyTable("geometry")) return;

	propertyRow("Width", "%u px", ris_ktxTexture2_GetWidth(texture));
	propertyRow("Height", "%u px", ris_ktxTexture2_GetHeight(texture));
	propertyRow("Depth", "%u", ris_ktxTexture2_GetDepth(texture));
	propertyRow("Dimensions", "%u", ris_ktxTexture2_GetNumDimensions(texture));
	propertyRow("Mip levels", "%u", ris_ktxTexture2_GetNumLevels(texture));
	propertyRow("Array layers", "%u", ris_ktxTexture2_GetNumLayers(texture));
	propertyRow("Array texture", "%s", yesNo(ris_ktxTexture2_IsArray(texture)));
	propertyRow("Faces", "%u", ris_ktxTexture2_GetNumFaces(texture));
	propertyRow("Cube map", "%s", yesNo(ris_ktxTexture2_IsCubemap(texture)));
	propertyRow("Generate mipmaps", "%s", yesNo(ris_ktxTexture2_GetGenerateMipmaps(texture)));

	ktxOrientationX x = {};
	ktxOrientationY y = {};
	ktxOrientationZ z = {};
	if (ris_ktxTexture2_GetOrientation(texture, &x, &y, &z) == KTX_SUCCESS)
		propertyRow("Orientation", "x=%s, y=%s, z=%s", orientationXName(x), orientationYName(y), orientationZName(z));

	ImGui::EndTable();
}

void drawFormat(ktxTexture2* header)
{
	if (!ImGui::CollapsingHeader("Format", ImGuiTreeNodeFlags_DefaultOpen)) return;
	if (!beginPropertyTable("format")) return;

	const VkFormat fileFormat = ris_ktxTexture2_GetVkFormat(header);
	const char* fileName = vkFormatName(fileFormat);
	if (fileName)
		propertyRow("vkFormat (file)", "%s (%d)", fileName, static_cast<int>(fileFormat));
	else
		propertyRow("vkFormat (file)", "%d", static_cast<int>(fileFormat));

	propertyRow("Block compressed", "%s", yesNo(ris_ktxTexture2_IsCompressed(header)));
	propertyRow("Needs transcoding", "%s", yesNo(ris_ktxTexture2_NeedsTranscoding(header)));
	propertyRow("Supercompression", "%s (%d)", supercompressionName(ris_ktxTexture2_GetSupercompressionScheme(header)),
	            static_cast<int>(ris_ktxTexture2_GetSupercompressionScheme(header)));
	propertyRow("Element size", "%u bytes", ris_ktxTexture2_GetElementSize(header));

	ris_ktxFormatInfo info = {};
	if (fileFormat != VK_FORMAT_UNDEFINED && ris_ktxGetFormatInfo(fileFormat, &info) == KTX_SUCCESS)
	{
		propertyRow("Block size", "%ux%ux%u texels", info.blockWidth, info.blockHeight, info.blockDepth);
		propertyRow("Bytes per block", "%u", info.bytesPerBlock);
	}

	ImGui::EndTable();
}

void drawColor(ktxTexture2* texture)
{
	if (!ImGui::CollapsingHeader("Color / DFD", ImGuiTreeNodeFlags_DefaultOpen)) return;
	if (!beginPropertyTable("color")) return;

	const khr_df_model_e model = ris_ktxTexture2_GetColorModel_e(texture);
	const khr_df_transfer_e transfer = ris_ktxTexture2_GetTransferFunction_e(texture);
	const khr_df_primaries_e primaries = ris_ktxTexture2_GetPrimaries_e(texture);
	propertyRow("Color model", "%s (%d)", colorModelName(model), static_cast<int>(model));
	propertyRow("Transfer function", "%s (%d)", transferName(transfer), static_cast<int>(transfer));
	propertyRow("Primaries", "%s (%d)", primariesName(primaries), static_cast<int>(primaries));
	propertyRow("Premultiplied alpha", "%s", yesNo(ris_ktxTexture2_GetPremultipliedAlpha(texture)));

	uint32_t components = 0;
	uint32_t componentBytes = 0;
	if (ris_ktxTexture2_GetComponentInfo(texture, &components, &componentBytes) == KTX_SUCCESS)
	{
		propertyRow("Components", "%u", components);
		propertyRow("Component size", "%u bytes", componentBytes);
	}
	else
	{
		propertyRow("Components", "%u", ris_ktxTexture2_GetNumComponents(texture));
	}

	propertyRow("DFD size", "%u bytes", ris_ktxTexture2_GetDfdSize(texture));
	ImGui::EndTable();
}

void drawData(ktxTexture2* header, ktxTexture2* image)
{
	if (!ImGui::CollapsingHeader("Image data", ImGuiTreeNodeFlags_DefaultOpen)) return;

	char sizeText[64];
	if (image)
	{
		formatBytes(sizeText, sizeof(sizeText), ris_ktxTexture2_GetDataSize(image));
		ImGui::Text("Loaded data size: %s", sizeText);
	}

	const uint32_t levels = ris_ktxTexture2_GetNumLevels(header);
	const uint32_t layers = ris_ktxTexture2_GetNumLayers(header);
	const uint32_t faces = ris_ktxTexture2_GetNumFaces(header);
	const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp;
	if (ImGui::BeginTable("levels", 6, flags))
	{
		ImGui::TableSetupColumn("Level");
		ImGui::TableSetupColumn("Size");
		ImGui::TableSetupColumn("Image size");
		ImGui::TableSetupColumn("Level size");
		ImGui::TableSetupColumn("Row pitch");
		ImGui::TableSetupColumn("Offset (0,0,0)");
		ImGui::TableHeadersRow();

		ktxTexture2* sizeSource = image ? image : header;
		for (uint32_t level = 0; level < levels; ++level)
		{
			const uint32_t width = ris_ktxTexture2_GetWidth(header) >> level;
			const uint32_t height = ris_ktxTexture2_GetHeight(header) >> level;
			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("%u", level);
			ImGui::TableSetColumnIndex(1);
			ImGui::Text("%ux%u", width == 0 ? 1 : width, height == 0 ? 1 : height);
			ImGui::TableSetColumnIndex(2);
			ImGui::Text("%zu", ris_ktxTexture2_GetImageSize(sizeSource, level));
			ImGui::TableSetColumnIndex(3);
			ImGui::Text("%zu", ris_ktxTexture2_GetLevelSize(sizeSource, level));
			ImGui::TableSetColumnIndex(4);
			ImGui::Text("%u", ris_ktxTexture2_GetRowPitch(sizeSource, level));
			ImGui::TableSetColumnIndex(5);
			size_t offset = 0;
			if (ris_ktxTexture2_GetImageOffset(sizeSource, level, 0, 0, &offset) == KTX_SUCCESS)
				ImGui::Text("%zu", offset);
			else
				ImGui::TextUnformatted("-");
		}
		ImGui::EndTable();
	}

	ImGui::TextDisabled("Layers: %u, faces: %u. Offsets are for layer 0, face/slice 0.", layers, faces);
}

void drawMetadata(ktxTexture2* texture)
{
	if (!ImGui::CollapsingHeader("Key/value metadata", ImGuiTreeNodeFlags_DefaultOpen)) return;

	const uint32_t count = ris_ktxTexture2_GetKVPairCount(texture);
	ImGui::Text("%u pair%s", count, count == 1 ? "" : "s");
	if (count == 0) return;

	const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp;
	if (!ImGui::BeginTable("kv", 2, flags)) return;
	ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthFixed, 220.0f);
	ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableHeadersRow();

	for (uint32_t i = 0; i < count; ++i)
	{
		const char* key = nullptr;
		uint32_t keyLen = 0;
		const void* value = nullptr;
		uint32_t valueLen = 0;
		if (ris_ktxTexture2_GetKVPair(texture, i, &key, &keyLen, &value, &valueLen) != KTX_SUCCESS) continue;
		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);
		ImGui::TextUnformatted(key ? key : "");
		ImGui::TableSetColumnIndex(1);
		ImGui::TextWrapped("%s", kvValueText(value, valueLen).c_str());
	}
	ImGui::EndTable();
}

void drawPreview(Viewer* viewer)
{
	ImGui::BeginChild("preview", ImVec2(0, 0), ImGuiChildFlags_Borders);
	ImGui::SeparatorText("Preview");
	if (!viewer->previewNote.empty()) ImGui::TextWrapped("%s", viewer->previewNote.c_str());
	if (viewer->preview)
	{
		const VkFormat previewFormat = ris_ktxTexture2_GetVkFormat(viewer->preview);
		const char* previewName = vkFormatName(previewFormat);
		if (previewName)
			ImGui::Text("Preview format: %s", previewName);
		else
			ImGui::Text("Preview format: %d", static_cast<int>(previewFormat));
	}

	if (viewer->glTexture == 0 || viewer->preview == nullptr)
	{
		ImGui::TextDisabled("No preview.");
		ImGui::EndChild();
		return;
	}

	const int levels = static_cast<int>(ris_ktxTexture2_GetNumLevels(viewer->preview));
	if (levels > 1)
	{
		ImGui::SliderInt("Mip level", &viewer->previewMip, 0, levels - 1);
		glBindTexture(viewer->glTarget, viewer->glTexture);
		glTexParameteri(viewer->glTarget, GL_TEXTURE_BASE_LEVEL, viewer->previewMip);
		glTexParameteri(viewer->glTarget, GL_TEXTURE_MAX_LEVEL, viewer->previewMip);
	}

	const uint32_t width = ris_ktxTexture2_GetWidth(viewer->preview) >> viewer->previewMip;
	const uint32_t height = ris_ktxTexture2_GetHeight(viewer->preview) >> viewer->previewMip;
	const float texW = static_cast<float>(width == 0 ? 1 : width);
	const float texH = static_cast<float>(height == 0 ? 1 : height);
	const ImVec2 avail = ImGui::GetContentRegionAvail();
	float scale = 1.0f;
	if (texW > 0.0f && texH > 0.0f)
	{
		const float scaleX = avail.x / texW;
		const float scaleY = avail.y / texH;
		scale = scaleX < scaleY ? scaleX : scaleY;
		if (scale > 1.0f) scale = 1.0f;
		if (scale <= 0.0f) scale = 1.0f;
	}

	// GLUpload stores the first KTX2 row at the bottom of the GL texture, so flip V for display.
	ImGui::Image(static_cast<ImTextureID>(viewer->glTexture), ImVec2(texW * scale, texH * scale), ImVec2(0, 1), ImVec2(1, 0));
	ImGui::Text("%ux%u", width == 0 ? 1 : width, height == 0 ? 1 : height);
	ImGui::EndChild();
}

void drawUi(SDL_Window* window, Viewer* viewer, bool* running)
{
	drawMenu(window, viewer, running);

	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(viewport->WorkPos);
	ImGui::SetNextWindowSize(viewport->WorkSize);
	ImGui::Begin("KTX2 properties", nullptr,
	             ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings);

	drawFileBar(window, viewer);
	ImGui::Separator();

	if (viewer->header)
	{
		ImGui::BeginChild("split", ImVec2(0, 0), ImGuiChildFlags_None);
		ImGui::BeginChild("properties", ImVec2(ImGui::GetContentRegionAvail().x * 0.58f, 0), ImGuiChildFlags_Borders);
		drawGeometry(viewer->header);
		drawFormat(viewer->header);
		drawColor(viewer->header);
		drawData(viewer->header, viewer->image);
		drawMetadata(viewer->header);
		ImGui::EndChild();
		ImGui::SameLine();
		drawPreview(viewer);
		ImGui::EndChild();
	}
	else
	{
		ImGui::TextWrapped("Open a .ktx2 file to inspect its properties. You can also drop a file onto this window.");
	}

	ImGui::End();
}

} // namespace

int main(int argc, char** argv)
{
	const char* path = argc > 1 ? argv[1] : RIS_KTX2_EXAMPLE_ASSET;

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
#ifdef __APPLE__
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	SDL_Window* window = SDL_CreateWindow("ris_ktx2 - KTX2 properties", 1280, 800, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	if (window == nullptr)
	{
		std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		SDL_Quit();
		return 1;
	}

	SDL_GLContext context = SDL_GL_CreateContext(window);
	if (context == nullptr || !gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress)))
	{
		std::fprintf(stderr, "OpenGL 3.3 core context failed: %s\n", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}
	SDL_GL_SetSwapInterval(1);

	Viewer viewer;
	viewer.glReady = ris_ktxLoadOpenGL(reinterpret_cast<PFNGLGETPROCADDRESS>(SDL_GL_GetProcAddress)) == KTX_SUCCESS;
	if (!viewer.glReady)
		std::fprintf(stderr, "ris_ktxLoadOpenGL failed; properties will still be shown without a preview.\n");

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplSDL3_InitForOpenGL(window, context);
	ImGui_ImplOpenGL3_Init("#version 330");

	loadFile(&viewer, path);

	bool running = true;
	while (running)
	{
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			ImGui_ImplSDL3_ProcessEvent(&event);
			if (event.type == SDL_EVENT_QUIT) running = false;
			if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) running = false;
			if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_F5 && !viewer.path.empty())
				loadFile(&viewer, viewer.path.c_str());
			if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_O && (event.key.mod & SDL_KMOD_CTRL))
				openFileDialog(window);
			if (event.type == SDL_EVENT_DROP_FILE && event.drop.data != nullptr)
				g_pendingPath = event.drop.data;
		}

		if (!g_pendingPath.empty())
		{
			loadFile(&viewer, g_pendingPath.c_str());
			g_pendingPath.clear();
		}

		ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();
		drawUi(window, &viewer, &running);
		ImGui::Render();

		int width = 0;
		int height = 0;
		SDL_GetWindowSizeInPixels(window, &width, &height);
		glViewport(0, 0, width, height);
		glClearColor(0.08f, 0.09f, 0.11f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
		SDL_GL_SwapWindow(window);
	}

	unload(&viewer);
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
	SDL_GL_DestroyContext(context);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
