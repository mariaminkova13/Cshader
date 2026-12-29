#pragma once

#include <iostream>
#include <filesystem>
#include <thread>
#include <chrono>
#include <vector>
#include <algorithm>
#include <functional>
#include <string>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <windows.h>
#include <tchar.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

#include <ctime>

#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#define IMGUI_DISABLE_OBSOLETE_FUNCTIONS

#include <glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <camera.h>
#include <config.h>
#include <shaderclass.h>
#include <fade.h>
#include <defs.h>

bool firstMouse = true;

// exepath
std::string getExecutableDir(){
     char path[MAX_PATH];
     DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);
     if (length == 0 || length == MAX_PATH)
     {
          throw std::runtime_error("Failed to get executable path.");
     }

     std::string exePath(path);
     size_t pos = exePath.find_last_of("\\/");
     if (pos != std::string::npos)
     {
          return exePath.substr(0, pos);
     }
     return exePath; // fallback
}

std::string exeDir = getExecutableDir();

// ImGui expects UTF-8; std::filesystem::path::string() narrows using the
// current codepage instead, which turns non-ASCII characters into '?'
std::string wideToUtf8(const std::wstring &wide)
{
     if (wide.empty())
          return std::string();
     int size = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), NULL, 0, NULL, NULL);
     std::string utf8(size, '\0');
     WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), utf8.data(), size, NULL, NULL);
     return utf8;
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void mouse_callback(GLFWwindow *window, double xpos, double ypos); //TODO if drag slider off window it looks around, wait for press
void processInput(GLFWwindow *window);

unsigned int settingsLeft, settingsRight, settingsTop, settingsBottom;

HWND hwnd;

std::string songsLocation = "/sound/";

// get all songs in folder with UTF-16
std::vector<std::filesystem::path> listSoundFiles(const std::string &dir)
{
     std::vector<std::filesystem::path> files;
     for (const auto &entry : std::filesystem::directory_iterator(dir))
     {
          if (entry.is_regular_file())
               files.push_back(entry.path());
     }
     return files;
}

std::vector<std::filesystem::path> songPaths = listSoundFiles(exeDir + songsLocation);

std::string songName = "[none]";

std::filesystem::path currentSongPath, prevSongPath;

void playRandomSongNow()
{
     if (prevSongPath.empty())
     {
          currentSongPath = songPaths[rand() % songPaths.size()];
     }
     else
     {
          // songPaths but without the previously played song
          std::vector<std::filesystem::path> songPathsOptions = songPaths;
          auto new_end = std::remove(songPathsOptions.begin(), songPathsOptions.end(), prevSongPath);
          songPathsOptions.erase(new_end, songPathsOptions.end());

          currentSongPath = songPathsOptions[rand() % songPathsOptions.size()];
     }

     songName = "'" + wideToUtf8(currentSongPath.filename().replace_extension().wstring()) + "'";

     mciSendStringW(L"close bgmusic", NULL, 0, NULL);

     // // use the wide MCI API with the path's native wstring so non-ASCII filenames
     // // reach MCI unmodified instead of being downgraded to the ANSI codepage
     std::wstring openCommand = L"open \"" + currentSongPath.wstring() + L"\" type mpegvideo alias bgmusic";
     DWORD openResult = mciSendStringW(openCommand.c_str(), NULL, 0, NULL);
     if (openResult != 0)
     {
          wchar_t mciError[256];
          mciGetErrorStringW(openResult, mciError, 256);
          std::wcerr << L"Error: Could not open sound: " << mciError << std::endl;
          return;
     }

     DWORD playResult = mciSendStringW(L"play bgmusic notify", NULL, 0, hwnd);
     if (playResult != 0)
     {
          wchar_t mciError[256];
          mciGetErrorStringW(playResult, mciError, 256);
          std::wcerr << L"Error: Could not play sound: " << mciError << std::endl;
     }
     prevSongPath = currentSongPath;
}

// custom window message: tells the main thread to start the next song
#define WM_PLAY_SONG (WM_APP + 1)

void playRandomSong()
{
     songName = "[none]";
     int delaySeconds = (rand() % 5) + 1;
     std::thread([delaySeconds]()
     {
          std::this_thread::sleep_for(std::chrono::seconds(delaySeconds));
          PostMessage(hwnd, WM_PLAY_SONG, 0, 0);
     }).detach();
}

WNDPROC g_prevWndProc;
GLFWwindow *g_window = nullptr;
// Renders and presents one frame; assigned once GL setup finishes so WM_SIZE can force a redraw
std::function<void()> g_renderFrame;

GLFWwindow *window;

LRESULT CALLBACK
WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
     switch (msg)
     {
     case WM_GETMINMAXINFO: // minimum window size
     {
          MINMAXINFO *mmi = (MINMAXINFO *)lParam;
          mmi->ptMinTrackSize.x = 1200;
          mmi->ptMinTrackSize.y = 1000;
          return 0;
     }
     case WM_SIZE:
     {
          // forward first so GLFW's own wndproc runs and fires framebuffer_size_callback
          LRESULT result = CallWindowProc(g_prevWndProc, hwnd, msg, wParam, lParam);
          if (wParam != SIZE_MINIMIZED && g_renderFrame)
          {
               g_renderFrame();
               glfwSwapBuffers(g_window);
          }
          return result;
     }
     case MM_MCINOTIFY:
          if (wParam == MCI_NOTIFY_SUCCESSFUL)
          {
               playRandomSong();
          }
          break;
     case WM_PLAY_SONG:
     {
          playRandomSongNow();
          return 0;
     }
     }
     return CallWindowProc(g_prevWndProc, hwnd, msg, wParam, lParam);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
     if (width == 0 || height == 0) return;

     glViewport(0, 0, width, height);
     SCR_WIDTH = width;
     SCR_HEIGHT = height;

     lowResWidth = SCR_WIDTH / pixelScale;
     lowResHeight = SCR_HEIGHT / pixelScale;
     glBindFramebuffer(GL_FRAMEBUFFER, pixelFBO);
     glBindTexture(GL_TEXTURE_2D, pixelColorTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glBindTexture(GL_TEXTURE_2D, pixelDepthTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, SCR_WIDTH, SCR_HEIGHT, 0, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, NULL);

     glBindFramebuffer(GL_FRAMEBUFFER, paniniFBO);
     glBindTexture(GL_TEXTURE_2D, paniniColorTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
     glBindTexture(GL_TEXTURE_2D, paniniDepthTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, lowResWidth, lowResHeight, 0, GL_RED, GL_FLOAT, NULL);

     // glBindFramebuffer(GL_FRAMEBUFFER, raymarchFBO);
     // glBindTexture(GL_TEXTURE_2D, raymarchColorTexture);
     // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

     glBindFramebuffer(GL_FRAMEBUFFER, ditherFBO);
     glBindTexture(GL_TEXTURE_2D, ditheredTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

     glBindFramebuffer(GL_FRAMEBUFFER, fadeFBO);
     glBindTexture(GL_TEXTURE_2D, fadeTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

     glBindFramebuffer(GL_FRAMEBUFFER, deditherFBO);
     glBindTexture(GL_TEXTURE_2D, deditheredTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

     glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO);
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindTexture(GL_TEXTURE_2D, colorBuffers[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, lowResWidth, lowResHeight, 0, GL_RGBA, GL_FLOAT, NULL);
     }
     for (unsigned int i = 0; i < 2; i++)
     {
          glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
          glBindTexture(GL_TEXTURE_2D, pingpongBuffer[i]);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, lowResWidth, lowResHeight, 0, GL_RGBA, GL_FLOAT, NULL);
     }

     glBindFramebuffer(GL_FRAMEBUFFER, vhsSceneFBO);
     glBindTexture(GL_TEXTURE_2D, bloomTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

     glBindFramebuffer(GL_FRAMEBUFFER, vhs1FBO);
     glBindTexture(GL_TEXTURE_2D, vhs1Texture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGBA, GL_FLOAT, NULL);

     glBindTexture(GL_TEXTURE_2D, normalTexture);
     glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB16F, SCR_WIDTH, SCR_HEIGHT, 0, GL_RGB, GL_FLOAT, NULL);

     glBindFramebuffer(GL_FRAMEBUFFER, 0);

     ditherShader->use();
     ditherShader->setVec2("screenResolution", lowResWidth, lowResHeight);

     deditherShader->use();
     deditherShader->setVec2("screenResolution", lowResWidth, lowResHeight);

     blurShader->use();
     blurShader->setVec2("screenResolution", lowResWidth, lowResHeight);

     outlineShader->use();
     // snap grid stays low-res on purpose: it's what gives the outline its chunky
     // pixel-snapped look even though it's now rasterized into a full-res target
     outlineShader->setVec2("resolution", lowResWidth, lowResHeight);
     outlineShader->setVec2("viewportSize", glm::vec2((float)SCR_WIDTH, (float)SCR_HEIGHT));
     // outline width is defined in low-res "pixels"; scale by pixelScale since it's
     // now measured against the full-res viewport, so it stays the same width
     // after panini downsamples this pass back down to lowRes
     outlineShader->setFloat("outlineWidthPixels", outlineWidthPixels * pixelScale);

     normalEdgeShader->use();
     normalEdgeShader->setVec2("resolution", SCR_WIDTH, SCR_HEIGHT);

     lightingShader->use();
     lightingShader->setVec2("resolution", SCR_WIDTH, SCR_HEIGHT);

     lightCubeShader->use();
     lightCubeShader->setVec2("resolution", SCR_WIDTH, SCR_HEIGHT);

     vhsShader1->use();
     vhsShader1->setVec2("screenResolution", SCR_WIDTH, SCR_HEIGHT);
     vhsShader2->use();
     vhsShader2->setVec2("screenResolution", SCR_WIDTH, SCR_HEIGHT);

     // raymarchShader->use();
     // raymarchShader->setVec2("iResolution", lowResWidth, lowResHeight);
}

// process all input
void processInput(GLFWwindow *window)
{
     bool escIsPressed = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
     bool altIsPressed = glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS;
     int mouseState = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
     bool locked = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;

     static bool mouseWasPressed = false;
     static bool dragStartedOnSettings = false;

     if ((escIsPressed || altIsPressed) && locked)
     {
          glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
     }

     if (mouseState == GLFW_PRESS)
     {
          if (!mouseWasPressed)
          {
               double startX, startY;
               glfwGetCursorPos(window, &startX, &startY);
               dragStartedOnSettings = startX > settingsLeft && startX < settingsRight && startY > settingsTop && startY < settingsBottom;
          }
          mouseWasPressed = true;

          if (!locked && dragStartedOnSettings)
          {
               return;
          }

          if (!locked)
          {
               double x, y;
               glfwGetCursorPos(window, &x, &y);

               lastX = (float)x;
               lastY = (float)y;
               firstMouse = false;
               glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
          }
     }
     else
     {
          mouseWasPressed = false;
     }

     if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
          camera.ProcessKeyboard(FORWARD, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
          camera.ProcessKeyboard(BACKWARD, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
          camera.ProcessKeyboard(LEFT, deltaTime);
     if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
          camera.ProcessKeyboard(RIGHT, deltaTime);

     static bool shiftWasPressed = false;
     bool shiftPressed = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
     if (shiftPressed && !shiftWasPressed)
          camera.IncreaseSpeed();
     if (!shiftPressed)
          camera.ResetSpeed();
     shiftWasPressed = shiftPressed;
}

void mouse_callback(GLFWwindow *window, double xposIn, double yposIn)
{
     if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED)
          return;
     float xpos = static_cast<float>(xposIn);
     float ypos = static_cast<float>(yposIn);

     if (firstMouse)
     {
          lastX = xpos;
          lastY = ypos;
          firstMouse = false;
     }

     float xoffset = xpos - lastX;
     float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

     lastX = xpos;
     lastY = ypos;

     camera.ProcessMouseMovement(xoffset, yoffset);
}

int initGlfw()
{
     glfwInit();
     glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
     glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
     glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

     // glfw window creation
     window = glfwCreateWindow(1200, 1000, "𝖘𝖆𝖉𝖌𝖗𝖑_𝟎𝟕'𝖘 𝖇𝖊𝖆𝖚𝖙𝖎𝖋𝖚𝖑 𝖘𝖙𝖞𝖑𝖎𝖟𝖊𝖉 𝖘𝖍𝖆𝖉𝖊𝖗", NULL, NULL);
     g_window = window;
     hwnd = glfwGetWin32Window(window);
     g_prevWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);

     RECT clientRect;
     if (GetClientRect(hwnd, &clientRect))
     {
          SCR_WIDTH = clientRect.right - clientRect.left;
          SCR_HEIGHT = clientRect.bottom - clientRect.top;
     }
     else
     {
          std::cerr << "Failed to get client rect.\n";
     };

     lowResWidth = SCR_WIDTH / pixelScale;
     lowResHeight = SCR_HEIGHT / pixelScale;

     glfwMakeContextCurrent(window);
     glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
     glfwSetCursorPosCallback(window, mouse_callback);
     glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

     // glad: load all OpenGL function pointers
     if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
     {
          std::cout << "Failed to initialize GLAD" << std::endl;
          return -1;
     }

     return 0;
}

ImGuiWindowFlags setting_window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize;
ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysAutoResize;

void initImGui(){
     IMGUI_CHECKVERSION();
     ImGui::CreateContext();
     ImGui_ImplGlfw_InitForOpenGL(window, true);
     ImGui_ImplOpenGL3_Init("#version 330");

     ImGuiIO &io = ImGui::GetIO();
     #ifdef _WIN32
          io.FontDefault = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\consola.ttf", 18.0f);
     #endif

     ImGui::StyleColorsClassic();
     ImGui::GetStyle().WindowRounding = 2.5f;
     ImGui::GetStyle().FrameRounding = 2.5f;
     ImGui::GetStyle().TabRounding = 2.5f;
     ImGui::GetStyle().ImageRounding = 2.5f;
     ImGui::GetStyle().ScrollbarRounding = 2.5f;
     ImGui::GetStyle().WindowPadding = ImVec2(20, 20);
     ImGui::GetStyle().FramePadding = ImVec2(15, 8);
     ImGui::GetStyle().ButtonTextAlign = ImVec2(0.5f, 0.5f);
     ImGui::GetStyle().FontScaleMain = 1.25f;
     ImGui::GetStyle().WindowBorderSize = 3.0f;
     ImGui::GetStyle().Alpha = 0.8f;
}

static bool musicPaused = false;

void doSettingsWindow()
{
    ImGui::Begin("Settings...", NULL, setting_window_flags);

     if (ImGui::CollapsingHeader("Lighting"))
     {
          if (ImGui::Checkbox("gouraudSpecular", &gouraudSpecular)){
               lightingShader->use();
               lightingShader->setBool("gouraud_specular", gouraudSpecular);
          }

          if (ImGui::Checkbox("gouraudDiffuse", &gouraudDiffuse)){
               lightingShader->use();
               lightingShader->setBool("gouraud_diffuse", gouraudDiffuse);
          }
     }

     if (ImGui::CollapsingHeader("Compression")){
          if (ImGui::SliderInt("pixelScale", &pixelScale, 2, 5))
          {
               lowResWidth = SCR_WIDTH / pixelScale;
               lowResHeight = SCR_HEIGHT / pixelScale;

               // pixelColorTexture/pixelDepthTexture/normalTexture are full-res now (panini
               // needs the un-pixelated scene) so they don't need to resize with pixelScale
               glBindFramebuffer(GL_FRAMEBUFFER, paniniFBO);
               glBindTexture(GL_TEXTURE_2D, paniniColorTexture);
               glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
               glBindTexture(GL_TEXTURE_2D, paniniDepthTexture);
               glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, lowResWidth, lowResHeight, 0, GL_RED, GL_FLOAT, NULL);

               // glBindTexture(GL_TEXTURE_2D, raymarchColorTexture);
               // glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

               glBindFramebuffer(GL_FRAMEBUFFER, ditherFBO);
               glBindTexture(GL_TEXTURE_2D, ditheredTexture);
               glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

               glBindFramebuffer(GL_FRAMEBUFFER, fadeFBO);
               glBindTexture(GL_TEXTURE_2D, fadeTexture);
               glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

               glBindFramebuffer(GL_FRAMEBUFFER, deditherFBO);
               glBindTexture(GL_TEXTURE_2D, deditheredTexture);
               glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);

               glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO);
               for (unsigned int i = 0; i < 2; i++)
               {
                    glBindTexture(GL_TEXTURE_2D, colorBuffers[i]);
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, lowResWidth, lowResHeight, 0, GL_RGBA, GL_FLOAT, NULL);
               }
               for (unsigned int i = 0; i < 2; i++)
               {
                    glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
                    glBindTexture(GL_TEXTURE_2D, pingpongBuffer[i]);
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, lowResWidth, lowResHeight, 0, GL_RGBA, GL_FLOAT, NULL);
               }

               glBindFramebuffer(GL_FRAMEBUFFER, 0);

               ditherShader->use();
               ditherShader->setVec2("screenResolution", lowResWidth, lowResHeight);

               deditherShader->use();
               deditherShader->setVec2("screenResolution", lowResWidth, lowResHeight);

               blurShader->use();
               blurShader->setVec2("screenResolution", lowResWidth, lowResHeight);

               // raymarchShader->use();
               // raymarchShader->setVec2("iResolution", lowResWidth, lowResHeight);
          }

     if (ImGui::Checkbox("Sharp Upscale", &sharpUpscaleEnabled)){
          upscaleFilter = sharpUpscaleEnabled ? GL_NEAREST : GL_LINEAR;

          glBindTexture(GL_TEXTURE_2D, paniniColorTexture);
          glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lowResWidth, lowResHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);

          glBindTexture(GL_TEXTURE_2D, colorBuffers[0]);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, upscaleFilter);
          glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, upscaleFilter);
     }

     if (ImGui::SliderInt("colorCount", &colorCount, 4, 32)){
          ditherShader->use();
          ditherShader->setInt("colorCount", colorCount);

          msPerStep = fadeDuration / (colorCount * 3 * 2);
          colorStepSize = 1.0f / colorCount;
          fadeShader->use();
          fadeShader->setFloat("stepSize", colorStepSize);

          deditherShader->use();
          deditherShader->setInt("colorCount", colorCount);
     }

     if (ImGui::SliderFloat("ditherStrength", &ditherStrength, 0, 1))
     {
          ditherShader->use();
          ditherShader->setFloat("ditherStrength", ditherStrength);
     }

     if (ImGui::Checkbox("purpDitherStyle", &purpDitherStyle))
     {
          ditherShader->use();
          ditherShader->setBool("purpDitherStyle", purpDitherStyle);
     }

     ImGui::BeginDisabled(purpDitherStyle);
     if (ImGui::SliderInt("bayerSize", &bayerFactor, 1, 4))
     {
          ditherShader->use();
          ditherShader->setInt("bayerFactor", bayerFactor);
     }
     ImGui::EndDisabled();

     if(ImGui::SliderFloat("de-dithering", &deditherStrength, 0, 1)){
          deditherShader->use();
          deditherShader->setFloat("deditherStrength", deditherStrength);
     }

     if (ImGui::SliderFloat("jitter", &jitter, 0, 0.99))
     {
          lightingShader->use();
          lightingShader->setFloat("jitter", jitter);

          outlineShader->use();
          outlineShader->setFloat("jitter", jitter);

          lightCubeShader->use();
          lightCubeShader->setFloat("jitter", jitter);
     }
}

if (ImGui::CollapsingHeader("Depth of Field"))
{
     ImGui::SeparatorText("Fog");
     if (ImGui::SliderFloat("fogDistance", &fogDistance, 10, 60))
     {
          lightingShader->use();
          lightingShader->setFloat("fogDistance", fogDistance);
          outlineShader->use();
          outlineShader->setFloat("fogDistance", fogDistance);
          normalEdgeShader->use();
          normalEdgeShader->setFloat("fogDistance", fogDistance);
     }

     if (ImGui::SliderFloat("maxFog", &maxFog, 0, 1))
     {
          lightingShader->use();
          lightingShader->setFloat("maxFog", maxFog);
          outlineShader->use();
          outlineShader->setFloat("maxFog", maxFog);
          normalEdgeShader->use();
          normalEdgeShader->setFloat("maxFog", maxFog);
     }

     ImGui::SeparatorText("VHS effect");
     ImGui::Checkbox("doVHS", &doVHS);

     ImGui::BeginDisabled(!doVHS);
     if (ImGui::SliderFloat("vhsBlendDistance", &vhsBlendDistance, 1, 20))
     {
          vhsShader1->use();
          vhsShader1->setFloat("vhsBlendDistance", vhsBlendDistance);
          vhsShader2->use();
          vhsShader2->setFloat("vhsBlendDistance", vhsBlendDistance);
     }
     if (ImGui::SliderFloat("vhsMinDistance", &vhsMinDistance, 0, 40))
     {
          vhsShader1->use();
          vhsShader1->setFloat("vhsMinDistance", vhsMinDistance);
          vhsShader2->use();
          vhsShader2->setFloat("vhsMinDistance", vhsMinDistance);
     }
     ImGui::EndDisabled();
}

     if (ImGui::CollapsingHeader("Vignette")){
          if (ImGui::SliderFloat("vigExtent", &vigExtent, 0.1, 0.25)){
               vignetteShader->use();
               vignetteShader->setFloat("vigExtent", vigExtent);
          }

          if (ImGui::SliderFloat("vigIntensity", &vigIntensity, 7, 16))
          {
               vignetteShader->use();
               vignetteShader->setFloat("vigIntensity", vigIntensity);
          }
     }

     if (ImGui::CollapsingHeader("Projection"))
     {
          if(ImGui::SliderFloat("FOV", &fov, 90, 200)){
               ZOOM = fov; //fixme?
               paniniShader->use();
               paniniShader->setFloat("fov_deg", fov);
          }

          if (ImGui::SliderFloat("paniniStrength", &paniniStrength, 0.25, 1))
          {
               paniniShader->use();
               paniniShader->setFloat("strength", paniniStrength);
          }

          if (ImGui::SliderFloat("panini_s", &panini_s, 0, 1))
          {
               paniniShader->use();
               paniniShader->setFloat("panini_s", panini_s);
          }
     }

     ImGui::SliderInt("bloomBlurIterations", &bloomBlurIterations, 2, 100);

     if (ImGui::SliderInt("kernelDistanceMultiplier", &kernelDistanceMultiplier, 1, 5)){
          blurShader->use();
          blurShader->setInt("kernelDistanceMultiplier", kernelDistanceMultiplier);
     }

     if (ImGui::SliderFloat("innerOutlineMultiplier", &innerOutlineMultiplier, 0, 0.5)){
          normalEdgeShader->use();
          normalEdgeShader->setFloat("innerOutlineMultiplier", innerOutlineMultiplier);
     }

     ImGui::Checkbox("worldOutline", &worldOutline);

     if (ImGui::CollapsingHeader("Fade")){
          if (ImGui::Button("doFade")) doFade();

          if (ImGui::SliderInt("fadeDuration", &fadeDuration, 500, 10000))
          {
               msPerStep = fadeDuration / (colorCount * 3 * 2);
          };

          if (ImGui::SliderInt("fadeMode", &fadeMode, 0, 1))
          {
               fadeShader->use();
               fadeShader->setInt("fadeMode", fadeMode);
          }
     }

     if (ImGui::Button(musicPaused ? "resume music###music" : "pause music###music"))
     {
          const wchar_t *cmd = musicPaused ? L"play bgmusic notify" : L"pause bgmusic";
          if (mciSendStringW(cmd, NULL, 0, hwnd) == 0) musicPaused = !musicPaused;
     }

     // update rect
     ImVec2 settingsPos = ImGui::GetWindowPos();
     ImVec2 settingsSize = ImGui::GetWindowSize();
     settingsLeft = settingsPos.x;
     settingsRight = settingsPos.x + settingsSize.x;
     settingsTop = settingsPos.y;
     settingsBottom = settingsPos.y + settingsSize.y;

     ImGui::End();
}

void doImGui(){
     ImGui_ImplOpenGL3_NewFrame();
     ImGui_ImplGlfw_NewFrame();
     ImGui::NewFrame();

     doSettingsWindow();

     ImGui::SetNextWindowPos(ImVec2(10, SCR_HEIGHT - 100));
     ImGui::Begin("info", NULL, window_flags);
     ImGui::Text("FPS: %.0f", ImGui::GetIO().Framerate);

     ImGui::Text("Song: %s", songName.c_str());
     ImGui::End();

     ImGui::Render();
     ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void setWindowRounding(){
     DWM_WINDOW_CORNER_PREFERENCE preference = DWMWCP_ROUNDSMALL;
     DwmSetWindowAttribute(
         hwnd,
         DWMWA_WINDOW_CORNER_PREFERENCE,
         &preference,
         sizeof(preference));
}

void setIcon(){
     std::string iconPath = exeDir + "/opengl.ico";
     HICON hIcon = (HICON)LoadImage(
         NULL, iconPath.c_str(), IMAGE_ICON, 32, 32, LR_LOADFROMFILE);

     if (hIcon)
     {
          SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
          SendMessage(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
     }
     else
     {
          MessageBox(hwnd, "Failed to load icon file.", "Error", MB_ICONERROR);
     }
}