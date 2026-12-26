#ifndef ATHENA_APPS_CONFORMANCE_VISUAL_HPP
#define ATHENA_APPS_CONFORMANCE_VISUAL_HPP

#include "apps/common/navigation.hpp"
#include "apps/common/text.hpp"
#include "tests/support/render_test.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

#if defined(_WIN32)
    #include <windows.h>
    #include <wincodec.h>
#endif

namespace athena
{
namespace apps
{
    enum class visual_view : uint8_t
    {
        athena = 0,
        brave = 1,
        diff = 2,
    };

    struct visual_case
    {
        uint16_t id;
        uint16_t percent;
    };

    constexpr std::array<visual_case, 12> visual_cases = {{
        {47u, 100u}, {48u, 25u}, {49u, 50u}, {50u, 75u}, {51u, 100u},
        {52u, 125u}, {53u, 150u}, {54u, 200u}, {55u, 250u}, {56u, 300u},
        {57u, 400u}, {58u, 500u},
    }};

    struct conformance_case_record
    {
        text<7u> id;
        text<96u> target;
        text<192u> directory;
        text<96u> mode;
        text<640u> purpose;
    };

    struct visual_scene
    {
        visual_scene() : package{}, frame{}, stats{}, package_storage{0, 0},
            different_pixels(0u), max_channel_delta(0u), case_id(47u), percent(100u),
            width(0u), height(0u) {}
        ~visual_scene() { athena_test_render_free(&package_storage); }
        visual_scene(const visual_scene&) = delete;
        visual_scene& operator=(const visual_scene&) = delete;

        std::vector<uint8_t> athena;
        std::vector<uint8_t> brave;
        std::vector<uint8_t> diff;
        athena_package_t package;
        athena_paint_frame_t frame;
        athena_render_stats_t stats;
        athena_test_render_buffer_t package_storage;
        uint32_t different_pixels;
        uint32_t max_channel_delta;
        uint16_t case_id;
        uint16_t percent;
        uint16_t width;
        uint16_t height;
    };

    inline bool visual_dimensions(const visual_scene& scene)
    {
        return scene.width == 640u && scene.height == 480u &&
            scene.athena.size() == ATHENA_TEST_RENDER_PIXEL_BYTES &&
            scene.brave.size() == scene.athena.size() &&
            scene.diff.size() == scene.athena.size();
    }

    inline void compare_visual(visual_scene& scene)
    {
        scene.diff.resize(scene.athena.size());
        scene.different_pixels = 0u;
        scene.max_channel_delta = 0u;
        for (size_t index = 0u; index < scene.athena.size(); index += 4u)
        {
            bool mismatch = false;
            for (uint8_t channel = 0u; channel < 4u; ++channel)
            {
                const uint8_t delta = (uint8_t)std::abs(
                    (int)scene.athena[index + channel] - (int)scene.brave[index + channel]);
                scene.max_channel_delta = (std::max)(scene.max_channel_delta, (uint32_t)delta);
                mismatch = mismatch || delta != 0u;
            }
            const uint32_t color = mismatch ? 0xFF00FFFFu : 0x000000FFu;
            scene.diff[index] = (uint8_t)(color >> 24u);
            scene.diff[index + 1u] = (uint8_t)(color >> 16u);
            scene.diff[index + 2u] = (uint8_t)(color >> 8u);
            scene.diff[index + 3u] = (uint8_t)color;
            scene.different_pixels += mismatch ? 1u : 0u;
        }
    }

    inline uint16_t visual_default_percent(uint16_t case_id)
    {
        return case_id >= 47u && case_id <= 58u ? visual_cases[case_id - 47u].percent : 0u;
    }

    inline bool render_visual_athena(const std::filesystem::path& root,
        visual_scene& scene, uint16_t case_id, uint16_t percent)
    {
        const std::filesystem::path path = case_id == 47u ?
            root / "tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb" :
            root / "tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb";
        athena_test_render_io_t io;
        text<4096u> native_path;
        const bool path_ready = native_path_text(path, native_path);
        if (!path_ready || !athena_test_render_allocate(&scene.package_storage, 65536u, 64u) ||
            athena_test_render_open(native_path.data, scene.package_storage.data,
                65536u, &scene.package, &scene.frame, &io) != ATHENA_STATUS_SUCCESS ||
            scene.package.read_calls != 2u || io.read_calls != 2u)
        {
            return false;
        }
        athena_zoom_config_t zoom = athena_zoom_create();
        if (athena_zoom_set_percent(&zoom, percent) != ATHENA_STATUS_SUCCESS ||
            athena_paint_open_zoom(&scene.package, 0, &zoom, &scene.frame) !=
                ATHENA_STATUS_SUCCESS)
        {
            return false;
        }
        if (case_id == 47u)
        {
            if (percent != 100u || scene.frame.commands.count != 3u ||
                scene.frame.batches.count != 1u || scene.frame.clips.count != 1u)
            {
                return false;
            }
        }
        else if (scene.frame.commands.count != 3u || scene.frame.batches.count != 2u ||
            scene.frame.clips.count != 1u)
        {
            return false;
        }
        ATHENA_ALIGNAS(64) uint8_t storage[64];
        athena_render_config_t config = athena_render_config_create();
        config.clear_color = 0xFFFFFFFFu;
        athena_render_context_t context;
        if (athena_render_init(&context, storage, (uint32_t)sizeof(storage), &config) !=
            ATHENA_STATUS_SUCCESS)
        {
            return false;
        }
        scene.athena.resize(ATHENA_TEST_RENDER_PIXEL_BYTES);
        athena_render_target_t target;
        if (athena_render_target_init(&target, 640u, 480u, scene.athena.data(),
                (uint32_t)scene.athena.size(), 0u) != ATHENA_STATUS_SUCCESS)
        {
            return false;
        }
        target.flags = static_cast<uint16_t>(percent == 100u ? 0u :
            static_cast<unsigned int>(ATHENA_RENDER_TARGET_ZOOMED));
        if (athena_render_draw(&context, &scene.frame, &target, &scene.stats) !=
                ATHENA_STATUS_SUCCESS ||
            athena_render_readback(&context, &target) != ATHENA_STATUS_SUCCESS)
        {
            return false;
        }
        if (athena_render_target_release(&context, &target) != ATHENA_STATUS_SUCCESS ||
            athena_render_release(&context) != ATHENA_STATUS_SUCCESS)
        {
            return false;
        }
        scene.case_id = case_id;
        scene.percent = percent;
        scene.width = 640u;
        scene.height = 480u;
        return case_id != 47u || (athena_bake_content_id(scene.athena.data(),
            (uint32_t)scene.athena.size()) == 0x1840DDC5u &&
            scene.stats.batch_count == 1u && scene.stats.command_count == 3u &&
            scene.stats.draw_call_count == 1u);
    }

#if defined(_WIN32)
    struct wic_objects
    {
        IWICImagingFactory* factory;
        IWICBitmapDecoder* decoder;
        IWICBitmapFrameDecode* frame;
        IWICFormatConverter* converter;
    };

    inline void release_wic(wic_objects& objects)
    {
        if (objects.converter != 0) objects.converter->Release();
        if (objects.frame != 0) objects.frame->Release();
        if (objects.decoder != 0) objects.decoder->Release();
        if (objects.factory != 0) objects.factory->Release();
        objects = {0, 0, 0, 0};
    }

    inline bool read_wic_png(const std::filesystem::path& path,
        std::vector<uint8_t>& pixels)
    {
        const HRESULT initialized = CoInitializeEx(0, COINIT_APARTMENTTHREADED);
        if (FAILED(initialized)) return false;
        wic_objects objects = {0, 0, 0, 0};
        bool success = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, 0,
            CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&objects.factory));
        const wchar_t* native_path = path.c_str();
        if (success)
        {
            success = SUCCEEDED(objects.factory->CreateDecoderFromFilename(
                native_path, 0, GENERIC_READ, WICDecodeMetadataCacheOnLoad,
                &objects.decoder));
        }
        if (success) success = SUCCEEDED(objects.decoder->GetFrame(0u, &objects.frame));
        UINT width = 0u;
        UINT height = 0u;
        if (success)
        {
            success = SUCCEEDED(objects.frame->GetSize(&width, &height)) &&
                width == 640u && height == 480u;
        }
        if (success) success = SUCCEEDED(objects.factory->CreateFormatConverter(&objects.converter));
        if (success)
        {
            success = SUCCEEDED(objects.converter->Initialize(objects.frame,
                GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0.0,
                WICBitmapPaletteTypeCustom));
        }
        if (success)
        {
            pixels.resize(ATHENA_TEST_RENDER_PIXEL_BYTES);
            success = SUCCEEDED(objects.converter->CopyPixels(0,
                ATHENA_TEST_RENDER_STRIDE, (UINT)pixels.size(), pixels.data()));
        }
        release_wic(objects);
        CoUninitialize();
        return success;
    }

    inline std::filesystem::path visual_reference(const std::filesystem::path& root,
        uint16_t case_id, uint16_t percent, const char* prefix, const char* extension)
    {
        char name[96];
        if (case_id == 47u)
        {
            std::snprintf(name, sizeof(name),
                "tests/cases/000047_source_to_pixel/golden/%s.%s", prefix, extension);
        }
        else
        {
            uint16_t reference_case = 0u;
            for (size_t index = 1u; index < visual_cases.size(); ++index)
            {
                if (visual_cases[index].percent == percent)
                {
                    reference_case = visual_cases[index].id;
                    break;
                }
            }
            if (reference_case != 0u)
            {
                std::snprintf(name, sizeof(name), "tests/cases/%06u_zoom_%03u/golden/%s.%s",
                    (unsigned int)reference_case, (unsigned int)percent, prefix, extension);
                return root / name;
            }
        }
        if (case_id != 47u)
        {
            std::snprintf(name, sizeof(name),
                "tests/cases/000048_zoom_025/golden/%s-%03u.%s", prefix,
                (unsigned int)percent, extension);
        }
        return root / name;
    }

    inline bool load_visual_brave(const std::filesystem::path& root, visual_scene& scene)
    {
        if (!read_wic_png(visual_reference(root, scene.case_id, scene.percent,
                "brave", "png"), scene.brave))
        {
            return false;
        }
        compare_visual(scene);
        if (!visual_dimensions(scene) || scene.different_pixels != 0u ||
            scene.max_channel_delta != 0u)
        {
            return false;
        }
        std::vector<uint8_t> expected_diff;
        return read_wic_png(visual_reference(root, scene.case_id, scene.percent,
            "diff", "png"), expected_diff) && expected_diff == scene.diff;
    }

    inline bool load_visual_case(const std::filesystem::path& root, visual_scene& scene,
        uint16_t case_id, uint16_t percent)
    {
        athena_test_render_free(&scene.package_storage);
        const bool rendered = render_visual_athena(root, scene, case_id, percent);
        if (!rendered)
        {
            std::fprintf(stderr, "visual render failed: case %06u, zoom %u\n",
                (unsigned int)case_id, (unsigned int)percent);
            return false;
        }
        const bool compared = load_visual_brave(root, scene);
        if (!compared)
        {
            std::fprintf(stderr, "visual comparison failed: case %06u, zoom %u, pixels %u, delta %u\n",
                (unsigned int)case_id, (unsigned int)percent, scene.different_pixels,
                scene.max_channel_delta);
        }
        return compared;
    }
#endif

    inline const std::vector<uint8_t>& visual_pixels(const visual_scene& scene,
        visual_view view)
    {
        return view == visual_view::brave ? scene.brave :
            (view == visual_view::diff ? scene.diff : scene.athena);
    }

    inline const char* visual_name(visual_view view)
    {
        return view == visual_view::brave ? "BRAVE" :
            (view == visual_view::diff ? "DIFF" : "ATHENA");
    }

    inline bool write_visual_ppm(const std::filesystem::path& path,
        const visual_scene& scene, visual_view view)
    {
        const std::vector<uint8_t>& pixels = visual_pixels(scene, view);
        if (pixels.size() != ATHENA_TEST_RENDER_PIXEL_BYTES) return false;
        std::FILE* output = open_file(path, "wb");
        if (output == 0) return false;
        std::fprintf(output, "P6\n%u %u\n255\n", scene.width, scene.height);
        for (size_t index = 0u; index < pixels.size(); index += 4u)
        {
            if (std::fwrite(pixels.data() + index, 1u, 3u, output) != 3u)
            {
                std::fclose(output);
                return false;
            }
        }
        return std::fclose(output) == 0;
    }

    inline bool visual_case_id(uint16_t case_id)
    {
        return case_id >= 47u && case_id <= 58u;
    }

    inline bool read_registry_lines(const std::filesystem::path& path,
        registry_lines& lines, size_t width)
    {
        std::ifstream input(path);
        if (!input || width == 0u || width > 512u) return false;
        registry_line line;
        while (input.getline(line.data, 513))
        {
            line.size = static_cast<uint16_t>(std::strlen(line.data));
            if (line.size > 512u || lines.size() >= 48u) return false;
            if (line.size != 0u && line.data[line.size - 1u] == '\r')
                line.data[--line.size] = '\0';
            if (line.size == 0u)
            {
                lines.emplace_back();
                continue;
            }
            for (size_t offset = 0u; offset < line.size; offset += width)
            {
                if (lines.size() >= 48u) return false;
                registry_line part;
                if (!part.assign(line.data + offset,
                    (std::min)(width, static_cast<size_t>(line.size) - offset))) return false;
                lines.push_back(part);
            }
        }
        return !input.bad() && !(input.fail() && !input.eof()) && !lines.empty();
    }

    inline bool load_registry_case(const std::filesystem::path& root,
        const conformance_case_record& record, registry_lines& manifest,
        registry_lines& html, registry_lines& css)
    {
        manifest.clear();
        html.clear();
        css.clear();
        const std::filesystem::path directory = root / "tests/cases" / record.directory.data;
        registry_line title;
        registry_line mode;
        if (!title.append_format("%s | %s", record.id.data, record.target.data) ||
            !mode.append_format("%s | registry metadata view", record.mode.data)) return false;
        manifest.push_back(title);
        manifest.push_back(mode);
        return read_registry_lines(directory / "case.txt", manifest, 72u) &&
            read_registry_lines(directory / "input/index.html", html, 64u) &&
            read_registry_lines(directory / "input/site.css", css, 64u);
    }

#if defined(_WIN32)
    class native_visual_window
    {
        const std::filesystem::path& root_;
        const std::vector<conformance_case_record>& cases_;
        visual_scene& scene_;
        registry_lines registry_manifest_;
        registry_lines registry_html_;
        registry_lines registry_css_;
        case_navigation navigation_;
        case_navigation zoom_repeat_;
        visual_view left_view_;
        HWND window_;
        std::vector<uint8_t> bgra_;
        athena_zoom_config_t zoom_;
        bool running_;
        bool success_;
        bool automation_control_;
        uint8_t automation_step_;
        uint16_t case_index_;
        uint16_t last_index_;
        int held_direction_;
        int held_zoom_;

        std::uint64_t tick() const
        {
            return automation_step_ != 0u ? (std::uint64_t)automation_step_ * 100u :
                (std::uint64_t)GetTickCount();
        }

        bool load_current()
        {
            if (!visual_case_id(scene_.case_id))
            {
                scene_.percent = 100u;
                if (athena_zoom_set_percent(&zoom_, 100u) != ATHENA_STATUS_SUCCESS ||
                    !load_registry_case(root_, cases_[case_index_], registry_manifest_,
                        registry_html_, registry_css_))
                {
                    success_ = false;
                    running_ = false;
                    return false;
                }
                return true;
            }
            if (!load_visual_case(root_, scene_, visual_cases[scene_.case_id - 47u].id,
                    zoom_.percent))
            {
                success_ = false;
                running_ = false;
                return false;
            }
            return true;
        }

        void drive_zoom(int direction)
        {
            if (!visual_case_id(scene_.case_id) || scene_.case_id == 47u || direction == 0)
            {
                return;
            }
            const uint32_t steps = zoom_repeat_.update((int8_t)direction, tick());
            const uint16_t previous = zoom_.percent;
            for (uint32_t index = 0u; index < (std::min)(steps, 19u); ++index)
            {
                if (athena_zoom_step(&zoom_, (int8_t)direction) == 0u)
                {
                    success_ = false;
                    running_ = false;
                    return;
                }
            }
            if (previous != zoom_.percent && load_current())
            {
                InvalidateRect(window_, 0, TRUE);
            }
        }

        void reset_zoom()
        {
            if (!visual_case_id(scene_.case_id) || scene_.case_id == 47u) return;
            held_zoom_ = 0;
            zoom_repeat_.update(0, tick());
            if (zoom_.percent != 100u)
            {
                if (athena_zoom_reset(&zoom_) != ATHENA_STATUS_SUCCESS)
                {
                    success_ = false;
                    running_ = false;
                    return;
                }
                if (load_current()) InvalidateRect(window_, 0, TRUE);
            }
        }

        void paint_registry(HDC device)
        {
            TextOutA(device, 8, 8, "ATHENA | REGISTRY METADATA", 26);
            TextOutA(device, 656, 8, "INPUT | HTML / CSS", 18);
            int line = 0;
            for (const registry_line& text : registry_manifest_)
            {
                TextOutA(device, 8, 40 + line * 17, text.data, (int)text.size);
                ++line;
            }
            line = 0;
            for (const registry_line& text : registry_html_)
            {
                TextOutA(device, 656, 40 + line * 17, text.data, (int)text.size);
                ++line;
            }
            ++line;
            for (const registry_line& text : registry_css_)
            {
                TextOutA(device, 656, 40 + line * 17, text.data, (int)text.size);
                ++line;
            }
            const char footer[] = "Left/Right: case | Esc: exit | metadata only, no feature conformance claim";
            TextOutA(device, 8, 524, footer, (int)(sizeof(footer) - 1u));
        }

        void paint(HDC device)
        {
            if (!visual_case_id(scene_.case_id))
            {
                paint_registry(device);
                return;
            }
            const std::vector<uint8_t>& left = visual_pixels(scene_, left_view_);
            const std::vector<uint8_t>& right = scene_.brave;
            if (left.size() != ATHENA_TEST_RENDER_PIXEL_BYTES ||
                right.size() != ATHENA_TEST_RENDER_PIXEL_BYTES) return;
            bgra_.resize(left.size());
            for (size_t index = 0u; index < left.size(); index += 4u)
            {
                bgra_[index] = left[index + 2u];
                bgra_[index + 1u] = left[index + 1u];
                bgra_[index + 2u] = left[index];
                bgra_[index + 3u] = left[index + 3u];
            }
            BITMAPINFO info;
            memset(&info, 0, sizeof(info));
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = (LONG)scene_.width;
            info.bmiHeader.biHeight = -(LONG)scene_.height;
            info.bmiHeader.biPlanes = 1u;
            info.bmiHeader.biBitCount = 32u;
            info.bmiHeader.biCompression = BI_RGB;
            SetDIBitsToDevice(device, 0, 0, scene_.width, scene_.height,
                0, 0, 0, scene_.height, bgra_.data(), &info, DIB_RGB_COLORS);
            for (size_t index = 0u; index < right.size(); index += 4u)
            {
                bgra_[index] = right[index + 2u];
                bgra_[index + 1u] = right[index + 1u];
                bgra_[index + 2u] = right[index];
                bgra_[index + 3u] = right[index + 3u];
            }
            SetDIBitsToDevice(device, 656, 0, scene_.width, scene_.height,
                0, 0, 0, scene_.height, bgra_.data(), &info, DIB_RGB_COLORS);
            char label[256];
            std::snprintf(label, sizeof(label),
                "%s | %06u | zoom %u%% | CSS %ux%u | Tab: view", visual_name(left_view_),
                (unsigned int)scene_.case_id, (unsigned int)scene_.percent,
                (unsigned int)scene_.frame.layout.profile.viewport_width,
                (unsigned int)scene_.frame.layout.profile.viewport_height);
            TextOutA(device, 8, 500, label, (int)std::strlen(label));
            const char right_label[] = "BRAVE | 159.1.101.67 | Left/Right: case | Esc: exit";
            TextOutA(device, 656, 500, right_label, (int)(sizeof(right_label) - 1u));
            char status[256];
            std::snprintf(status, sizeof(status),
                "different pixels: %u | max channel delta: %u | Ctrl+plus/minus/0 or Ctrl+wheel: zoom",
                scene_.different_pixels, scene_.max_channel_delta);
            TextOutA(device, 8, 524, status, (int)std::strlen(status));
        }

        static LRESULT CALLBACK procedure(HWND window, UINT message, WPARAM wparam,
            LPARAM lparam)
        {
            native_visual_window* self = (native_visual_window*)GetWindowLongPtrW(
                window, GWLP_USERDATA);
            if (message == WM_NCCREATE)
            {
                const CREATESTRUCTW* create = (const CREATESTRUCTW*)lparam;
                self = (native_visual_window*)create->lpCreateParams;
                SetWindowLongPtrW(window, GWLP_USERDATA, (LONG_PTR)self);
            }
            if (self == 0) return DefWindowProcW(window, message, wparam, lparam);
            if (message == WM_PAINT)
            {
                PAINTSTRUCT paint;
                HDC device = BeginPaint(window, &paint);
                self->paint(device);
                EndPaint(window, &paint);
                return 0;
            }
            if (message == WM_MOUSEWHEEL)
            {
                if (((GetKeyState(VK_CONTROL) & 0x8000) != 0) || self->automation_control_)
                {
                    self->drive_zoom(GET_WHEEL_DELTA_WPARAM(wparam) > 0 ? 1 : -1);
                    self->held_zoom_ = 0;
                    self->zoom_repeat_.update(0, self->tick());
                }
                return 0;
            }
            if (message == WM_KEYDOWN || message == WM_KEYUP)
            {
                const bool down = message == WM_KEYDOWN;
                const int direction = wparam == VK_RIGHT ? 1 :
                    (wparam == VK_LEFT ? -1 : 0);
                if (direction != 0)
                {
                    if (down)
                    {
                        self->held_direction_ = direction;
                        self->navigation_.update((int8_t)direction, self->tick());
                    }
                    else
                    {
                        self->held_direction_ = 0;
                        self->navigation_.update(0, self->tick());
                    }
                    return 0;
                }
                const bool control = ((GetKeyState(VK_CONTROL) & 0x8000) != 0) ||
                    self->automation_control_;
                const int zoom_direction = (wparam == VK_ADD || wparam == VK_OEM_PLUS) ? 1 :
                    ((wparam == VK_SUBTRACT || wparam == VK_OEM_MINUS) ? -1 : 0);
                if (control && zoom_direction != 0)
                {
                    if (down)
                    {
                        self->held_zoom_ = zoom_direction;
                        self->drive_zoom(zoom_direction);
                    }
                    else
                    {
                        self->held_zoom_ = 0;
                        self->zoom_repeat_.update(0, self->tick());
                    }
                    return 0;
                }
                if (control && down && (wparam == VK_NUMPAD0 || wparam == '0'))
                {
                    self->reset_zoom();
                    return 0;
                }
                if (wparam == VK_TAB && down)
                {
                    self->left_view_ = (visual_view)(((uint8_t)self->left_view_ + 1u) % 3u);
                    InvalidateRect(window, 0, TRUE);
                }
                else if (wparam == VK_ESCAPE && down)
                {
                    DestroyWindow(window);
                }
                return 0;
            }
            if (message == WM_CLOSE)
            {
                DestroyWindow(window);
                return 0;
            }
            if (message == WM_DESTROY)
            {
                self->running_ = false;
                return 0;
            }
            return DefWindowProcW(window, message, wparam, lparam);
        }

    public:
        explicit native_visual_window(const std::filesystem::path& root,
            visual_scene& scene, uint16_t case_index, visual_view initial_view,
            const std::vector<conformance_case_record>& cases)
            : root_(root), cases_(cases), scene_(scene), left_view_(initial_view), window_(0),
              zoom_(athena_zoom_create()), running_(true), success_(true),
              automation_control_(false), automation_step_(0u), case_index_(case_index),
              last_index_(case_index), held_direction_(0), held_zoom_(0)
        {
            navigation_.reset((uint16_t)cases_.size());
            for (uint16_t index = 0u; index < case_index_; ++index) navigation_.next();
            zoom_repeat_.reset(19u);
            (void)athena_zoom_set_percent(&zoom_, scene.percent);
            (void)load_current();
        }

        bool run(bool automation)
        {
            if (!success_) return false;
            if (scene_.different_pixels != 0u || scene_.max_channel_delta != 0u)
                return false;
            const wchar_t class_name[] = L"AthenaConformanceVisualWindow";
            WNDCLASSEXW description;
            memset(&description, 0, sizeof(description));
            description.cbSize = sizeof(description);
            description.lpfnWndProc = procedure;
            description.hInstance = GetModuleHandleW(0);
            description.hCursor = LoadCursor(0, IDC_ARROW);
            description.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
            description.lpszClassName = class_name;
            if (RegisterClassExW(&description) == 0 &&
                GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
            RECT rectangle = {0, 0, 1296, 548};
            AdjustWindowRect(&rectangle, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU |
                WS_MINIMIZEBOX, FALSE);
            window_ = CreateWindowExW(0, class_name,
                automation ? L"Athena conformance window smoke" : L"Athena conformance",
                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                CW_USEDEFAULT, CW_USEDEFAULT, rectangle.right - rectangle.left,
                rectangle.bottom - rectangle.top, 0, 0, GetModuleHandleW(0), this);
            if (window_ == 0) return false;
            HDC device = GetDC(window_);
            if (device != 0)
            {
                paint(device);
                ReleaseDC(window_, device);
            }
            ShowWindow(window_, automation ? SW_HIDE : SW_SHOWNORMAL);
            while (running_)
            {
                MSG message;
                while (PeekMessageW(&message, window_, 0u, 0u, PM_REMOVE))
                {
                    TranslateMessage(&message);
                    DispatchMessageW(&message);
                }
                navigation_.update((int8_t)held_direction_, tick());
                if (last_index_ != navigation_.index())
                {
                    last_index_ = navigation_.index();
                    case_index_ = last_index_;
                    scene_.case_id = 0u;
                    for (uint16_t digit = 0u; digit < 6u; ++digit)
                        scene_.case_id = static_cast<uint16_t>(scene_.case_id * 10u +
                            cases_[case_index_].id.data[digit] - '0');
                    const uint16_t percent = visual_case_id(scene_.case_id) ?
                        visual_default_percent(scene_.case_id) : 100u;
                    if (athena_zoom_set_percent(&zoom_, percent) != ATHENA_STATUS_SUCCESS ||
                        !load_current())
                    {
                        success_ = false;
                    }
                    InvalidateRect(window_, 0, TRUE);
                }
                drive_zoom(held_zoom_);
                if (automation)
                {
                    ++automation_step_;
                    if (automation_step_ == 4u) PostMessageW(window_, WM_KEYDOWN, VK_RIGHT, 0);
                    else if (automation_step_ == 8u) PostMessageW(window_, WM_KEYUP, VK_RIGHT, 0);
                    else if (automation_step_ == 12u) PostMessageW(window_, WM_KEYDOWN, VK_LEFT, 0);
                    else if (automation_step_ == 16u) PostMessageW(window_, WM_KEYUP, VK_LEFT, 0);
                    else if (automation_step_ == 20u) PostMessageW(window_, WM_KEYDOWN, VK_TAB, 0);
                    else if (automation_step_ == 24u || automation_step_ == 28u ||
                        automation_step_ == 32u || automation_step_ == 36u ||
                        automation_step_ == 40u)
                    {
                        automation_control_ = true;
                        if (automation_step_ == 24u)
                            PostMessageW(window_, WM_KEYDOWN, VK_ADD, 0);
                        else if (automation_step_ == 28u)
                            PostMessageW(window_, WM_KEYUP, VK_ADD, 0);
                        else if (automation_step_ == 32u)
                            PostMessageW(window_, WM_MOUSEWHEEL, 120u << 16u, 0);
                        else if (automation_step_ == 36u)
                            PostMessageW(window_, WM_MOUSEWHEEL, (WPARAM)(DWORD)-7864320, 0);
                        else
                            PostMessageW(window_, WM_KEYDOWN, '0', 0);
                    }
                    else if (automation_step_ >= 48u) PostMessageW(window_, WM_CLOSE, 0, 0);
                }
                Sleep(2u);
            }
            const bool result = success_ && navigation_.index() == case_index_ &&
                (!automation || (left_view_ == visual_view::brave && zoom_.percent == 100u));
            if (automation && result)
            {
                if (visual_case_id(scene_.case_id))
                {
                    std::printf("visual smoke: case %06u, native window, zoom controls and zero diff: success\n",
                        (unsigned int)scene_.case_id);
                }
                else
                {
                    std::printf("registry smoke: case %06u, native metadata window and navigation: success\n",
                        (unsigned int)scene_.case_id);
                }
            }
            return result;
        }
    };
#endif

    inline bool run_visual(const std::filesystem::path& root, visual_view view,
        const std::filesystem::path& output, bool automation, uint16_t case_id,
        const std::vector<conformance_case_record>& cases)
    {
        size_t case_index = 0u;
        while (case_index < cases.size())
        {
            uint16_t current = 0u;
            for (uint16_t digit = 0u; digit < 6u; ++digit)
                current = static_cast<uint16_t>(current * 10u +
                    cases[case_index].id.data[digit] - '0');
            if (current == case_id) break;
            ++case_index;
        }
        if (case_index == cases.size()) return false;
        visual_scene scene;
        scene.case_id = case_id;
        if (!visual_case_id(case_id))
        {
            if (!output.empty()) return false;
            registry_lines manifest;
            registry_lines html;
            registry_lines css;
            if (!load_registry_case(root, cases[case_index], manifest, html, css)) return false;
#if defined(_WIN32)
            native_visual_window window(root, scene, (uint16_t)case_index, view, cases);
            return window.run(automation);
#else
            if (automation)
            {
                std::printf("registry smoke: %06u, metadata validation: success; native window is Windows-only\n",
                    (unsigned int)case_id);
            }
            else
            {
                for (const registry_line& line : manifest) std::printf("%s\n", line.data);
                for (const registry_line& line : html) std::printf("%s\n", line.data);
                for (const registry_line& line : css) std::printf("%s\n", line.data);
            }
            return true;
#endif
        }
        if (!render_visual_athena(root, scene, case_id, visual_default_percent(case_id)))
            return false;
#if defined(_WIN32)
        if (!load_visual_brave(root, scene)) return false;
#else
        scene.brave = scene.athena;
        compare_visual(scene);
        scene.brave[0] ^= 1u;
        compare_visual(scene);
        if (scene.different_pixels != 1u || scene.max_channel_delta != 1u) return false;
        scene.brave = scene.athena;
        compare_visual(scene);
#endif
        if (!output.empty()) return write_visual_ppm(output, scene, view);
#if defined(_WIN32)
        native_visual_window window(root, scene, (uint16_t)case_index, view, cases);
        return window.run(automation);
#else
        if (automation)
        {
            std::printf("visual smoke: %06u, Athena RGBA8 and mismatch checks: success; native window is Windows-only\n",
                (unsigned int)case_id);
        }
        else
        {
            std::printf("%06u | %s | 640x480 | zoom %u | different pixels: %u\n",
                (unsigned int)case_id, visual_name(view), (unsigned int)scene.percent,
                scene.different_pixels);
        }
        return true;
#endif
    }
}
}

#endif
