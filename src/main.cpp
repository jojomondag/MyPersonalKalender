#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include "app.h"
#include "theme.h"

int main(int, char**) {
    // DPI awareness — must be set BEFORE SDL_Init
    SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "permonitorv2");

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return 1;

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window* window = SDL_CreateWindow(
        "My Personal Kalender",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 800,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) { SDL_Quit(); return 1; }

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);

    // Compute DPI scale from the OS display DPI setting
    // (drawable/window ratio is 1.0 with permonitorv2 — both are physical pixels)
    float dpiScale = 1.0f;
    {
        float ddpi = 96.0f;
        int di = SDL_GetWindowDisplayIndex(window);
        if (SDL_GetDisplayDPI(di, &ddpi, nullptr, nullptr) == 0)
            dpiScale = ddpi / 96.0f;
        if (dpiScale < 1.0f) dpiScale = 1.0f;
    }

    Theme::dpiScale = dpiScale;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    // Load fonts scaled by DPI
    // Base sizes tuned for ultrawide / high-res displays
    const float szSmall  = 16.0f * dpiScale;   // labels, activity titles
    const float szNormal = 20.0f * dpiScale;   // body text, dialog fields
    const float szLarge  = 28.0f * dpiScale;   // banner week/date text
    const float szHuge   = 36.0f * dpiScale;   // banner clock

    const char* fontPath = "C:\\Windows\\Fonts\\segoeui.ttf";
    Fonts::small_  = io.Fonts->AddFontFromFileTTF(fontPath, szSmall);
    Fonts::normal_ = io.Fonts->AddFontFromFileTTF(fontPath, szNormal);
    Fonts::large_  = io.Fonts->AddFontFromFileTTF(fontPath, szLarge);
    Fonts::huge_   = io.Fonts->AddFontFromFileTTF(fontPath, szHuge);
    if (!Fonts::small_) {
        Fonts::small_  = io.Fonts->AddFontDefault();
        Fonts::normal_ = Fonts::small_;
        Fonts::large_  = Fonts::small_;
        Fonts::huge_   = Fonts::small_;
    }

    const char* boldFontPath = "C:\\Windows\\Fonts\\segoeuib.ttf";
    ImFont* boldLarge = io.Fonts->AddFontFromFileTTF(boldFontPath, szLarge);
    ImFont* boldHuge  = io.Fonts->AddFontFromFileTTF(boldFontPath, szHuge);
    if (boldLarge) Fonts::large_ = boldLarge;
    if (boldHuge) Fonts::huge_ = boldHuge;

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 330");

    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.FrameRounding = 4.0f * dpiScale;
    style.GrabRounding = 4.0f * dpiScale;
    style.FramePadding = ImVec2(6.0f * dpiScale, 4.0f * dpiScale);
    style.ItemSpacing = ImVec2(8.0f * dpiScale, 6.0f * dpiScale);
    style.ScrollbarSize = 14.0f * dpiScale;
    style.GrabMinSize = 12.0f * dpiScale;
    style.Colors[ImGuiCol_WindowBg] = ImGui::ColorConvertU32ToFloat4(Theme::Background);

    App app;

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_CLOSE) running = false;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        app.render();

        ImGui::Render();
        int w, h;
        SDL_GL_GetDrawableSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.1f, 0.1f, 0.18f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
