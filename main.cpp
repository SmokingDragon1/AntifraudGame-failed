#include <SDL2/SDL.h>
#include <emscripten.h>
#include <GLES3/gl3.h>
#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_sdl2.h"
#include "imgui/backends/imgui_impl_opengl3.h"

using namespace std;
SDL_Window* win; SDL_GLContext ctx;
int state = 0; int level = 1; int hp = 100; 
float timeAccum = 0; float shake = 0; float countdown = 5.0f;
char pwd[64] = ""; int sliderVal = 0;
int connectLeft = -1; vector<pair<int,int>> lines;
string typewriterText = "【绝密任务】诈骗集团正在行动，需要你潜入系统摧毁他们的加密网络。准备接收情报...";

void CenterText(const string& text, ImVec4 color = ImVec4(1,1,1,1)) {
    float w = ImGui::CalcTextSize(text.c_str()).x;
    ImGui::SetCursorPosX((700.0f - w) * 0.5f);
    ImGui::TextColored(color, "%s", text.c_str());
}

void Damage(int amt) {
    hp -= amt; shake = 0.4f; 
    if (hp <= 0) state = 99; // Game Over
}

void Loop() {
    SDL_Event e; while (SDL_PollEvent(&e)) ImGui_ImplSDL2_ProcessEvent(&e);
    ImGui_ImplOpenGL3_NewFrame(); ImGui_ImplSDL2_NewFrame(); ImGui::NewFrame();
    float dt = ImGui::GetIO().DeltaTime; timeAccum += dt;
    if (shake > 0) shake -= dt * 2.0f;

    // 动态雷达背景绘制
    ImVec2 p = ImGui::GetWindowPos();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    if (state == 99) ImGui::SetNextWindowBgAlpha(1.0f); // Game over 全黑

    ImGui::SetNextWindowPos(ImVec2(50 + sin(timeAccum*50)*shake*10, 50 + cos(timeAccum*50)*shake*10), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(700, 500), ImGuiCond_Always);
    ImGui::Begin("Anti-Fraud Protocol", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoTitleBar);

    // 画背景
    ImColor bgColor = (hp < 40) ? ImColor(60, 20, 20) : ImColor(20, 25, 35);
    draw->AddRectFilled(p, ImVec2(p.x+700, p.y+500), bgColor);
    for (int i = 0; i < 700; i += 40) draw->AddLine(ImVec2(p.x+i, p.y), ImVec2(p.x+i, p.y+500), ImColor(255,255,255,10));
    for (int i = 0; i < 500; i += 40) draw->AddLine(ImVec2(p.x, p.y+i), ImVec2(p.x+700, p.y+i), ImColor(255,255,255,10));
    draw->AddCircle(ImVec2(p.x+350, p.y+250), 200 + sin(timeAccum*3)*20, ImColor(0, 255, 255, 30), 64, 2.0f); // 雷达波纹

    // 顶部状态栏
    ImGui::SetCursorPos(ImVec2(20, 20));
    ImGui::TextColored(ImVec4(0,1,1,1), "特工：反诈小卫士   |   连接状态：安全");
    ImGui::SetCursorPos(ImVec2(550, 20));
    ImGui::TextColored(hp < 40 ? ImVec4(1,0,0,1) : ImVec4(0,1,0,1), "警觉值 (HP): %d%%", hp);
    ImGui::SetCursorPosY(50); ImGui::Separator(); ImGui::Spacing();

    if (state == 0) {
        ImGui::SetCursorPosY(150);
        CenterText("【绝密任务】", ImVec4(1,0.5f,0,1));
        ImGui::Spacing();
        if (timeAccum < 6.0f) CenterText(typewriterText.substr(0, (int)(timeAccum * 15)) + "_");
        else {
            CenterText(typewriterText);
            ImGui::Spacing(); ImGui::SetCursorPosX(250);
            if (ImGui::Button("接受任务，开始潜入", ImVec2(200, 50))) state = 1;
        }
    } 
    else if (state == 1) {
        if (level == 1) { // 找茬关
            CenterText("【第 1 关：虚假购物】截获一段聊天记录，点击其中 1 个异常关键词：");
            ImGui::SetCursorPosY(150); ImGui::Spacing();
            ImGui::SetCursorPosX(100); ImGui::TextWrapped("骗子说：“亲，这款原价8999的苹果手机，因为我们搞活动，现在只要 99.9 元，不过平台抽成太高，你加我 微信 直接转账，我立马给你发顺丰！”");
            ImGui::SetCursorPosY(250);
            if (ImGui::Button("8999", ImVec2(100, 40))) Damage(20);
            ImGui::SameLine(); if (ImGui::Button("99.9元", ImVec2(100, 40))) Damage(20);
            ImGui::SameLine(); if (ImGui::Button("加微信私下转账", ImVec2(150, 40))) { level = 2; }
            ImGui::SameLine(); if (ImGui::Button("顺丰", ImVec2(100, 40))) Damage(20);
        } 
        else if (level == 2) { // 连环对话
            CenterText("【第 2 关：冒充客服】有人打电话说你的快递丢失，要进行双倍理赔。");
            ImGui::SetCursorPosY(150); CenterText("第一步：你需要提供什么给他？");
            ImGui::Spacing(); ImGui::SetCursorPosX(250);
            if (ImGui::Button("提供银行卡号和密码", ImVec2(200, 40))) Damage(30);
            ImGui::SetCursorPosX(250);
            if (ImGui::Button("只提供订单号去官方核实", ImVec2(200, 40))) { level = 3; }
        }
        else if (level == 3) { // 限时拆除
            CenterText("【第 3 关：屏幕共享】你的电脑正被远程控制，快点切断它！", ImVec4(1,0,0,1));
            ImGui::SetCursorPosY(150); CenterText("剩余时间：" + to_string((int)max(0.0f, countdown)) + "秒");
            countdown -= dt; // 倒计时逻辑
            if (countdown <= 0) Damage(50); // 超时扣血重来
            ImGui::SetCursorPosY(250); ImGui::SetCursorPosX(250);
            if (ImGui::Button("点击切断网络连接", ImVec2(200, 60))) { level = 4; countdown = 5.0f; }
        }
        else if (level == 4) { // 连线
            CenterText("【第 4 关：暗语解密】连接对应的诈骗手法：");
            const char* L[] = {"aqzh", "gxpm", "dskp"};
            const char* R[] = {"屏幕共享", "垫付卡片", "安全账户"};
            for(int i=0; i<3; i++) {
                ImGui::SetCursorPos(ImVec2(200, 130 + i*70));
                if(ImGui::Button(L[i], ImVec2(120, 40))) connectLeft = i;
                ImGui::SetCursorPos(ImVec2(400, 130 + i*70));
                if(ImGui::Button(R[i], ImVec2(120, 40))) {
                    if(connectLeft != -1) {
                        bool ok = (connectLeft==0 && i==2)||(connectLeft==1 && i==0)||(connectLeft==2 && i==1);
                        if(ok) { lines.push_back({connectLeft, i}); connectLeft = -1; if(lines.size()==3) level=5; }
                        else { Damage(20); connectLeft = -1; lines.clear(); }
                    }
                }
            }
            for(auto& ln : lines) draw->AddLine(ImVec2(p.x+320, p.y+150+ln.first*70), ImVec2(p.x+400, p.y+150+ln.second*70), ImColor(0,255,0), 3.0f);
        }
        else if (level == 5) { // 终极解锁
            CenterText("【最终关：反诈核心】输入你的反诈专线找回最终密钥：");
            ImGui::SetCursorPosY(150); ImGui::SetCursorPosX(250);
            ImGui::SetNextItemWidth(200);
            ImGui::InputText("##pwd", pwd, 64);
            ImGui::SetCursorPosY(220); ImGui::SetCursorPosX(250);
            if (ImGui::Button("验证密钥", ImVec2(200, 50))) {
                if (string(pwd) == "96110") state = 2;
                else { Damage(20); pwd[0] = '\0'; }
            }
        }
    } 
    else if (state == 2) {
        ImGui::SetCursorPosY(180);
        CenterText("任务成功！你摧毁了诈骗集团的核心！", ImVec4(0,1,0,1));
        ImGui::Spacing(); CenterText("称号：反诈特工");
        ImGui::SetCursorPosY(300); ImGui::SetCursorPosX(250);
        if (ImGui::Button("重新开始", ImVec2(200, 50))) { state = 0; level = 1; hp = 100; timeAccum = 0; lines.clear(); pwd[0]='\0'; }
    }
    else if (state == 99) {
        ImGui::SetCursorPosY(180);
        CenterText("任务失败！你的警觉值归零，资金已被转移...", ImVec4(1,0,0,1));
        ImGui::SetCursorPosY(300); ImGui::SetCursorPosX(250);
        if (ImGui::Button("重新接受任务", ImVec2(200, 50))) { state = 0; level = 1; hp = 100; timeAccum = 0; lines.clear(); pwd[0]='\0'; }
    }

    ImGui::End();
    ImGui::Render(); 
    glViewport(0,0,(int)ImGui::GetIO().DisplaySize.x,(int)ImGui::GetIO().DisplaySize.y);
    glClearColor(0.02f,0.03f,0.05f,1.0f); glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); SDL_GL_SwapWindow(win);
}
int main() {
    SDL_Init(SDL_INIT_VIDEO); SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    win = SDL_CreateWindow("Game", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, SDL_WINDOW_OPENGL);
    ctx = SDL_GL_CreateContext(win); SDL_GL_MakeCurrent(win, ctx);
    
    ImGui::CreateContext(); 
    ImGui::GetIO().Fonts->AddFontFromFileTTF("font.ttf", 22.0f, NULL, ImGui::GetIO().Fonts->GetGlyphRangesChineseSimplifiedCommon());
    ImGui::StyleColorsDark(); 
    
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f; style.FrameRounding = 6.0f;
    style.Colors[ImGuiCol_Button] = ImVec4(0.2f, 0.3f, 0.5f, 0.8f);

    ImGui_ImplSDL2_InitForOpenGL(win, ctx); 
    ImGui_ImplOpenGL3_Init("#version 300 es");
    emscripten_set_main_loop(Loop, 0, 1); 
    return 0;
}