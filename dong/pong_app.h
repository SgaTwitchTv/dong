#pragma once

#include <windows.h>
#include <string>

class pong_app
{
public:
    explicit pong_app(HINSTANCE instance);
    ~pong_app();

    int run(int show_command);

private:
    static constexpr int main_client_width = 200;
    static constexpr int main_client_height = 300;

    static constexpr int ball_size = 20;
    static constexpr int paddle_width = 70;
    static constexpr int paddle_height = 12;
    static constexpr int paddle_margin_bottom = 10;

    static constexpr UINT_PTR timer_id = 1;
    static constexpr UINT timer_interval_ms = 50;

    static std::wstring const s_main_class_name;
    static std::wstring const s_ball_class_name;
    static std::wstring const s_paddle_class_name;

    HINSTANCE m_instance{};
    HWND m_main{};
    HWND m_ball{};
    HWND m_paddle{};

    HBRUSH m_main_brush{};
    HBRUSH m_ball_brush{};
    HBRUSH m_paddle_brush{};

    bool m_game_over{ false };

    // Ball position in main-client coordinates
    int m_ball_x{ 0 };
    int m_ball_y{ 0 };
    int m_ball_dx{ 4 };
    int m_ball_dy{ 4 };

    // Paddle position in main-client coordinates
    int m_paddle_x{ 0 };

private:
    bool register_classes();

    HWND create_main_window();
    HWND create_ball_window(HWND owner);
    HWND create_paddle_window(HWND owner);

    static LRESULT CALLBACK main_window_proc_static(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
    static LRESULT CALLBACK ball_window_proc_static(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
    static LRESULT CALLBACK paddle_window_proc_static(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

    LRESULT main_window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
    LRESULT simple_colored_window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, HBRUSH brush);

    void initialize_game();
    void update_child_positions();
    void update_ball();
    void update_paddle_from_mouse();
    void stop_game();

    RECT get_main_client_rect_screen() const;
    RECT get_paddle_rect_client() const;
    RECT get_ball_rect_client() const;

    void center_main_window();
};
