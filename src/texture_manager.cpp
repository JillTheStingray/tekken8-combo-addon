#define STB_IMAGE_IMPLEMENTATION
#include "texture_manager.h"
#include <stb_image.h>
#include <reshade_api_device.hpp>
#include <unordered_map>
#include <filesystem>
#include <vector>
#include <string>

namespace TextureManager {

struct GpuTexture {
    reshade::api::resource      resource = { 0 };
    reshade::api::resource_view srv      = { 0 };
    ImTextureID                 imgui_id = nullptr;
    uint32_t                    width    = 0;
    uint32_t                    height   = 0;
};

static std::unordered_map<std::string, GpuTexture> g_textures;

// All 41 slugs the notation parser can emit (40 inputs + separator)
static const std::vector<std::string> ALL_SLUGS = {
    "n","f","b","u","d",
    "df","db","uf","ub",
    "fh","bh","uh","dh",
    "dfh","dbh","ufh","ubh",
    "F","B","U","D",              // hold caps — map to same as lowercase hold
    "1","2","3","4",
    "12","13","14","23","24","34",
    "123","124","134","234","1234",
    "jf","hold","holdmax",
    "tilde","delay",
    "switch","bracket_op","bracket_cl",
    "fe","dp",
    "follow",                      // ► separator arrow
};

static std::wstring s_assets_dir;

void init(reshade::api::device* device, const std::wstring& assets_dir) {
    s_assets_dir = assets_dir;

    for (auto& slug : ALL_SLUGS) {
        std::filesystem::path png_path = std::filesystem::path(assets_dir) / "input" / (slug + ".png");
        if (!std::filesystem::exists(png_path)) continue;

        int w = 0, h = 0, channels = 0;
        stbi_uc* pixels = stbi_load(png_path.string().c_str(), &w, &h, &channels, STBI_rgb_alpha);
        if (!pixels) continue;

        // ── Create GPU texture ────────────────────────────────────────────
        reshade::api::resource_desc desc = {};
        desc.type                  = reshade::api::resource_type::texture_2d;
        desc.texture.width         = (uint32_t)w;
        desc.texture.height        = (uint32_t)h;
        desc.texture.depth_or_layers = 1;
        desc.texture.levels        = 1;
        desc.texture.format        = reshade::api::format::r8g8b8a8_unorm;
        desc.usage                 = reshade::api::resource_usage::shader_resource;
        desc.flags                 = reshade::api::resource_flags::none;
        desc.heap                  = reshade::api::memory_heap::gpu_only;

        reshade::api::resource tex_res = { 0 };
        if (!device->create_resource(desc, nullptr,
                reshade::api::resource_usage::copy_dest, &tex_res)) {
            stbi_image_free(pixels);
            continue;
        }

        // Upload pixel data
        reshade::api::subresource_data init_data = {};
        init_data.data        = pixels;
        init_data.row_pitch   = (uint32_t)(w * 4);
        init_data.slice_pitch = (uint32_t)(w * h * 4);
        device->upload_texture_region(init_data, tex_res, 0, nullptr);

        stbi_image_free(pixels);

        // ── Create shader resource view ───────────────────────────────────
        reshade::api::resource_view_desc srv_desc = {};
        srv_desc.type                  = reshade::api::resource_view_type::texture_2d;
        srv_desc.format                = reshade::api::format::r8g8b8a8_unorm;
        srv_desc.texture.first_level   = 0;
        srv_desc.texture.level_count   = 1;
        srv_desc.texture.first_layer   = 0;
        srv_desc.texture.layer_count   = 1;

        reshade::api::resource_view srv = { 0 };
        if (!device->create_resource_view(tex_res,
                reshade::api::resource_usage::shader_resource, srv_desc, &srv)) {
            device->destroy_resource(tex_res);
            continue;
        }

        // On DX12, resource_view::handle is the GPU descriptor handle —
        // exactly what ImGui's DX12 backend expects as ImTextureID
        GpuTexture gt;
        gt.resource = tex_res;
        gt.srv      = srv;
        gt.imgui_id = reinterpret_cast<ImTextureID>(srv.handle);
        gt.width    = (uint32_t)w;
        gt.height   = (uint32_t)h;
        g_textures[slug] = gt;
    }
}

void destroy_all(reshade::api::device* device) {
    for (auto& [slug, tex] : g_textures) {
        if (tex.srv.handle)      device->destroy_resource_view(tex.srv);
        if (tex.resource.handle) device->destroy_resource(tex.resource);
    }
    g_textures.clear();
}

ImTextureID get_texture_id(const std::string& slug) {
    auto it = g_textures.find(slug);
    return (it != g_textures.end()) ? it->second.imgui_id : nullptr;
}

bool get_texture_size(const std::string& slug, uint32_t& out_w, uint32_t& out_h) {
    auto it = g_textures.find(slug);
    if (it == g_textures.end()) return false;
    out_w = it->second.width;
    out_h = it->second.height;
    return true;
}

} // namespace TextureManager
