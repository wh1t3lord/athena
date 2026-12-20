#ifndef ATHENA_APPS_CONFORMANCE_VISUAL_HPP
#define ATHENA_APPS_CONFORMANCE_VISUAL_HPP

#include "apps/common/navigation.hpp"
#include "tests/support/render_test.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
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

    struct visual_scene
    {
        std::vector<uint8_t> athena;
        std::vector<uint8_t> brave;
        std::vector<uint8_t> diff;
        athena_render_stats_t stats;
        uint32_t different_pixels;
        uint32_t max_channel_delta;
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

    inline bool render_visual_athena(const std::filesystem::path& root, visual_scene& scene)
    {
        const std::filesystem::path path = root /
            "tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb";
        ATHENA_ALIGNAS(64) uint8_t bytes[ATHENA_TEST_RENDER_PACKAGE_CAPACITY];
        ATHENA_ALIGNAS(64) uint8_t storage[64];
        athena_package_t package;
        athena_paint_frame_t frame;
        athena_test_render_io_t io;
        if (athena_test_render_open(path.string().c_str(), bytes, (uint32_t)sizeof(bytes),
                &package, &frame, &io) != ATHENA_STATUS_SUCCESS ||
            package.read_calls != 2u || io.read_calls != 2u ||
            frame.commands.count != 3u || frame.batches.count != 1u ||
            frame.clips.count != 1u)
        {
            return false;
        }
        athena_render_config_t config = athena_render_config_create();
        config.clear_color = 0xFFFFFFFFu;
        config.runtime_flags = 0u;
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
        if (athena_render_draw(&context, &frame, &target, &scene.stats) !=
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
        scene.width = 640u;
        scene.height = 480u;
        return athena_bake_content_id(scene.athena.data(),
            (uint32_t)scene.athena.size()) == 0x1840DDC5u &&
            scene.stats.batch_count == 1u && scene.stats.command_count == 3u &&
            scene.stats.draw_call_count == 1u;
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
        if (FAILED(initialized))
        {
            return false;
        }
        wic_objects objects = {0, 0, 0, 0};
        bool success = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, 0,
            CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&objects.factory));
        const std::wstring native_path = path.wstring();
        if (success)
        {
            success = SUCCEEDED(objects.factory->CreateDecoderFromFilename(
                native_path.c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnLoad,
                &objects.decoder));
        }
        if (success)
        {
            success = SUCCEEDED(objects.decoder->GetFrame(0u, &objects.frame));
        }
        UINT width = 0u;
        UINT height = 0u;
        if (success)
        {
            success = SUCCEEDED(objects.frame->GetSize(&width, &height)) &&
                width == 640u && height == 480u;
        }
        if (success)
        {
            success = SUCCEEDED(objects.factory->CreateFormatConverter(&objects.converter));
        }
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

    inline bool load_visual_brave(const std::filesystem::path& root, visual_scene& scene)
    {
        if (!read_wic_png(root / "tests/cases/000047_source_to_pixel/golden/brave.png",
                scene.brave))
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
        return read_wic_png(root / "tests/cases/000047_source_to_pixel/golden/diff.png",
            expected_diff) && expected_diff == scene.diff;
    }
#else
    inline bool load_visual_brave(const std::filesystem::path&, visual_scene&)
    {
        return false;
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
        if (pixels.size() != ATHENA_TEST_RENDER_PIXEL_BYTES)
        {
            return false;
        }
        std::FILE* output = std::fopen(path.string().c_str(), "wb");
        if (output == 0)
        {
            return false;
        }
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

#if defined(_WIN32)
    class native_visual_window
    {
        const visual_scene& scene_;
        case_navigation navigation_;
        visual_view left_view_;
        HWND window_;
        std::vector<uint8_t> bgra_;
        bool running_;
        uint8_t automation_step_;
        uint16_t case_index_;
        uint16_t last_index_;
        int held_direction_;

        void paint(HDC device)
        {
            const std::vector<uint8_t>& left = visual_pixels(scene_, left_view_);
            const std::vector<uint8_t>& right = scene_.brave;
            if (left.size() != ATHENA_TEST_RENDER_PIXEL_BYTES ||
                right.size() != ATHENA_TEST_RENDER_PIXEL_BYTES)
            {
                return;
            }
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
            const std::string left_label = std::string(visual_name(left_view_)) +
                " | 000047 | Tab: cycle left view";
            const std::string right_label = "BRAVE | 159.1.101.67 | Left/Right: case | Esc: exit";
            TextOutA(device, 8, 500, left_label.c_str(), (int)left_label.size());
            TextOutA(device, 656, 500, right_label.c_str(), (int)right_label.size());
            const std::string status = "different pixels: " +
                std::to_string(scene_.different_pixels) + " | max channel delta: " +
                std::to_string(scene_.max_channel_delta);
            TextOutA(device, 8, 524, status.c_str(), (int)status.size());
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
            if (self == 0)
            {
                return DefWindowProcW(window, message, wparam, lparam);
            }
            if (message == WM_PAINT)
            {
                PAINTSTRUCT paint;
                HDC device = BeginPaint(window, &paint);
                self->paint(device);
                EndPaint(window, &paint);
                return 0;
            }
            if (message == WM_KEYDOWN || message == WM_KEYUP)
            {
                const int direction = wparam == VK_RIGHT ? 1 :
                    (wparam == VK_LEFT ? -1 : 0);
                if (direction != 0)
                {
                    if (message == WM_KEYDOWN)
                    {
                        self->held_direction_ = direction;
                        self->navigation_.update((int8_t)direction, GetTickCount());
                    }
                    else
                    {
                        self->held_direction_ = 0;
                        self->navigation_.update(0, GetTickCount());
                    }
                }
                else if (wparam == VK_TAB && message == WM_KEYDOWN)
                {
                    self->left_view_ = (visual_view)(((uint8_t)self->left_view_ + 1u) % 3u);
                    InvalidateRect(window, 0, TRUE);
                }
                else if (wparam == VK_ESCAPE && message == WM_KEYDOWN)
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
        explicit native_visual_window(const visual_scene& scene, uint16_t case_index,
            uint16_t case_count, visual_view initial_view)
            : scene_(scene), left_view_(initial_view), window_(0),
              running_(true), automation_step_(0u), case_index_(case_index),
              last_index_(case_index), held_direction_(0)
        {
            navigation_.reset(case_count);
            for (uint16_t index = 0u; index < case_index_; ++index)
            {
                navigation_.next();
            }
        }

        bool run(bool automation)
        {
            if (scene_.different_pixels != 0u || scene_.max_channel_delta != 0u)
            {
                return false;
            }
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
                GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            {
                return false;
            }
            RECT rectangle = {0, 0, 1296, 548};
            AdjustWindowRect(&rectangle, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU |
                WS_MINIMIZEBOX, FALSE);
            window_ = CreateWindowExW(0, class_name,
                automation ? L"Athena conformance window smoke" : L"Athena conformance",
                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                CW_USEDEFAULT, CW_USEDEFAULT, rectangle.right - rectangle.left,
                rectangle.bottom - rectangle.top, 0, 0, GetModuleHandleW(0), this);
            if (window_ == 0)
            {
                return false;
            }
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
                navigation_.update((int8_t)held_direction_, GetTickCount());
                if (last_index_ != navigation_.index())
                {
                    last_index_ = navigation_.index();
                    InvalidateRect(window_, 0, TRUE);
                }
                if (automation)
                {
                    ++automation_step_;
                    if (automation_step_ == 4u)
                    {
                        PostMessageW(window_, WM_KEYDOWN, VK_RIGHT, 0);
                    }
                    else if (automation_step_ == 8u)
                    {
                        PostMessageW(window_, WM_KEYUP, VK_RIGHT, 0);
                    }
                    else if (automation_step_ == 12u)
                    {
                        PostMessageW(window_, WM_KEYDOWN, VK_LEFT, 0);
                    }
                    else if (automation_step_ == 16u)
                    {
                        PostMessageW(window_, WM_KEYUP, VK_LEFT, 0);
                    }
                    else if (automation_step_ == 20u)
                    {
                        PostMessageW(window_, WM_KEYDOWN, VK_TAB, 0);
                    }
                    else if (automation_step_ >= 28u)
                    {
                        PostMessageW(window_, WM_CLOSE, 0, 0);
                    }
                }
                Sleep(2u);
            }
            const bool success = navigation_.index() == case_index_ &&
                (!automation || left_view_ == visual_view::brave);
            if (automation && success)
            {
                std::printf("visual smoke: 640x480, native window and zero-diff comparison: success\n");
            }
            return success;
        }
    };
#endif

    inline bool run_visual(const std::filesystem::path& root, visual_view view,
        const std::filesystem::path& output, bool automation, uint16_t case_index,
        uint16_t case_count)
    {
        visual_scene scene;
        memset(&scene.stats, 0, sizeof(scene.stats));
        scene.different_pixels = 0u;
        scene.max_channel_delta = 0u;
        scene.width = 0u;
        scene.height = 0u;
        if (!render_visual_athena(root, scene))
        {
            return false;
        }
#if defined(_WIN32)
        if (!load_visual_brave(root, scene))
        {
            return false;
        }
#else
        (void)case_index;
        (void)case_count;
        scene.brave = scene.athena;
        compare_visual(scene);
        scene.brave[0] ^= 1u;
        compare_visual(scene);
        if (scene.different_pixels != 1u || scene.max_channel_delta != 1u)
        {
            return false;
        }
        scene.brave = scene.athena;
        compare_visual(scene);
#endif
        if (!output.empty())
        {
            return write_visual_ppm(output, scene, view);
        }
#if defined(_WIN32)
        native_visual_window window(scene, case_index, case_count, view);
        return window.run(automation);
#else
        if (automation)
        {
            std::printf("visual smoke: 640x480, Athena RGBA8 and mismatch checks: success; native window is Windows-only\n");
        }
        else
        {
            std::printf("000047 | %s | 640x480 | different pixels: %u\n",
                visual_name(view), scene.different_pixels);
        }
        return true;
#endif
    }
}
}

#endif
