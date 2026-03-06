#include "pong_app.h"

#include <stdexcept>

std::wstring const pong_app::s_main_class_name = L"PongMainWindowClass";
std::wstring const pong_app::s_ball_class_name = L"PongBallWindowClass";
std::wstring const pong_app::s_paddle_class_name = L"PongPaddleWindowClass";

pong_app::pong_app(HINSTANCE instance)
    : m_instance(instance)
{
    m_main_brush = CreateSolidBrush(RGB(255, 255, 0));   // yellow
    m_ball_brush = CreateSolidBrush(RGB(255, 0, 0));     // red
    m_paddle_brush = CreateSolidBrush(GetSysColor(COLOR_ACTIVECAPTION));

    if (!m_main_brush || !m_ball_brush || !m_paddle_brush)
        throw std::runtime_error("Brush creation failed.");

    if (!register_classes())
        throw std::runtime_error("Class registration failed.");

    m_main = create_main_window();
    if (!m_main)
        throw std::runtime_error("Main window creation failed.");

    m_ball = create_ball_window(m_main);
    if (!m_ball)
        throw std::runtime_error("Ball window creation failed.");

    m_paddle = create_paddle_window(m_main);
    if (!m_paddle)
        throw std::runtime_error("Paddle window creation failed.");

    initialize_game();
}

pong_app::~pong_app()
{
    if (m_main_brush) DeleteObject(m_main_brush);
    if (m_ball_brush) DeleteObject(m_ball_brush);
    if (m_paddle_brush) DeleteObject(m_paddle_brush);
}

bool pong_app::register_classes()
{
    WNDCLASSEXW wc{};

    wc.cbSize = sizeof(wc);
    wc.hInstance = m_instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpfnWndProc = main_window_proc_static;
    wc.lpszClassName = s_main_class_name.c_str();
    wc.hbrBackground = m_main_brush;
    wc.style = CS_HREDRAW | CS_VREDRAW;

    if (!RegisterClassExW(&wc))
        return false;

    wc = {};
    wc.cbSize = sizeof(wc);
    wc.hInstance = m_instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpfnWndProc = ball_window_proc_static;
    wc.lpszClassName = s_ball_class_name.c_str();
    wc.hbrBackground = m_ball_brush;

    if (!RegisterClassExW(&wc))
        return false;

    wc = {};
    wc.cbSize = sizeof(wc);
    wc.hInstance = m_instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpfnWndProc = paddle_window_proc_static;
    wc.lpszClassName = s_paddle_class_name.c_str();
    wc.hbrBackground = m_paddle_brush;

    if (!RegisterClassExW(&wc))
        return false;

    return true;
}

HWND pong_app::create_main_window()
{
    RECT rc{ 0, 0, main_client_width, main_client_height };

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    DWORD ex_style = WS_EX_LAYERED | WS_EX_TOPMOST;

    AdjustWindowRectEx(&rc, style, FALSE, ex_style);

    HWND hwnd = CreateWindowExW(
        ex_style,
        s_main_class_name.c_str(),
        L"Pong",
        style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        nullptr,
        nullptr,
        m_instance,
        this
    );

    if (hwnd)
    {
        // 20% transparency = alpha about 51
        SetLayeredWindowAttributes(hwnd, 0, 51, LWA_ALPHA);
    }

    return hwnd;
}

HWND pong_app::create_ball_window(HWND owner)
{
    HWND hwnd = CreateWindowExW(
        WS_EX_TOPMOST,
        s_ball_class_name.c_str(),
        L"",
        WS_POPUP | WS_VISIBLE,
        0, 0,
        ball_size, ball_size,
        owner,
        nullptr,
        m_instance,
        this
    );

    if (hwnd)
    {
        HRGN region = CreateEllipticRgn(0, 0, ball_size, ball_size);
        SetWindowRgn(hwnd, region, TRUE);
        // region is now owned by the system after successful SetWindowRgn
    }

    return hwnd;
}

HWND pong_app::create_paddle_window(HWND owner)
{
    return CreateWindowExW(
        WS_EX_TOPMOST,
        s_paddle_class_name.c_str(),
        L"",
        WS_POPUP | WS_VISIBLE,
        0, 0,
        paddle_width, paddle_height,
        owner,
        nullptr,
        m_instance,
        this
    );
}

LRESULT CALLBACK pong_app::main_window_proc_static(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    pong_app* app = nullptr;

    if (msg == WM_NCCREATE)
    {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        app = static_cast<pong_app*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }
    else
    {
        app = reinterpret_cast<pong_app*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (!app)
        return DefWindowProcW(hwnd, msg, wparam, lparam);

    return app->main_window_proc(hwnd, msg, wparam, lparam);
}

LRESULT CALLBACK pong_app::ball_window_proc_static(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    pong_app* app = reinterpret_cast<pong_app*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (msg == WM_NCCREATE)
    {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        app = static_cast<pong_app*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }

    if (!app)
        return DefWindowProcW(hwnd, msg, wparam, lparam);

    return app->simple_colored_window_proc(hwnd, msg, wparam, lparam, app->m_ball_brush);
}

LRESULT CALLBACK pong_app::paddle_window_proc_static(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    pong_app* app = reinterpret_cast<pong_app*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (msg == WM_NCCREATE)
    {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
        app = static_cast<pong_app*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }

    if (!app)
        return DefWindowProcW(hwnd, msg, wparam, lparam);

    return app->simple_colored_window_proc(hwnd, msg, wparam, lparam, app->m_paddle_brush);
}

LRESULT pong_app::simple_colored_window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam, HBRUSH brush)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
    {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wparam), &rc, brush);
        return 1;
    }
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(dc, &rc, brush);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

void pong_app::initialize_game()
{
    m_game_over = false;

    m_ball_x = (main_client_width - ball_size) / 2;
    m_ball_y = main_client_height / 3;

    m_ball_dx = 4;
    m_ball_dy = 4;

    m_paddle_x = (main_client_width - paddle_width) / 2;

    update_child_positions();
}

RECT pong_app::get_main_client_rect_screen() const
{
    RECT client{};
    GetClientRect(m_main, &client);

    POINT tl{ client.left, client.top };
    POINT br{ client.right, client.bottom };

    ClientToScreen(m_main, &tl);
    ClientToScreen(m_main, &br);

    RECT result{};
    result.left = tl.x;
    result.top = tl.y;
    result.right = br.x;
    result.bottom = br.y;
    return result;
}

RECT pong_app::get_paddle_rect_client() const
{
    RECT rc{};
    rc.left = m_paddle_x;
    rc.top = main_client_height - paddle_margin_bottom - paddle_height;
    rc.right = rc.left + paddle_width;
    rc.bottom = rc.top + paddle_height;
    return rc;
}

RECT pong_app::get_ball_rect_client() const
{
    RECT rc{};
    rc.left = m_ball_x;
    rc.top = m_ball_y;
    rc.right = rc.left + ball_size;
    rc.bottom = rc.top + ball_size;
    return rc;
}

void pong_app::update_child_positions()
{
    RECT client_screen = get_main_client_rect_screen();
    RECT paddle_rc = get_paddle_rect_client();
    RECT ball_rc = get_ball_rect_client();

    MoveWindow(
        m_ball,
        client_screen.left + ball_rc.left,
        client_screen.top + ball_rc.top,
        ball_size,
        ball_size,
        TRUE
    );

    MoveWindow(
        m_paddle,
        client_screen.left + paddle_rc.left,
        client_screen.top + paddle_rc.top,
        paddle_width,
        paddle_height,
        TRUE
    );
}

void pong_app::update_paddle_from_mouse()
{
    POINT cursor{};
    GetCursorPos(&cursor);

    RECT client_screen = get_main_client_rect_screen();

    int mouse_x_in_client = cursor.x - client_screen.left;
    int desired_x = mouse_x_in_client - paddle_width / 2;

    if (desired_x < 0)
        desired_x = 0;
    if (desired_x > main_client_width - paddle_width)
        desired_x = main_client_width - paddle_width;

    m_paddle_x = desired_x;

    update_child_positions();
}

void pong_app::update_ball()
{
    if (m_game_over)
        return;

    m_ball_x += m_ball_dx;
    m_ball_y += m_ball_dy;

    // left/right bounce
    if (m_ball_x <= 0)
    {
        m_ball_x = 0;
        m_ball_dx = -m_ball_dx;
    }
    else if (m_ball_x + ball_size >= main_client_width)
    {
        m_ball_x = main_client_width - ball_size;
        m_ball_dx = -m_ball_dx;
    }

    // top bounce
    if (m_ball_y <= 0)
    {
        m_ball_y = 0;
        m_ball_dy = -m_ball_dy;
    }

    RECT ball_rc = get_ball_rect_client();
    RECT paddle_rc = get_paddle_rect_client();

    // paddle collision only when moving downward
    if (m_ball_dy > 0)
    {
        bool horizontal_overlap =
            ball_rc.right > paddle_rc.left &&
            ball_rc.left < paddle_rc.right;

        bool vertical_hit =
            ball_rc.bottom >= paddle_rc.top &&
            ball_rc.top < paddle_rc.bottom;

        if (horizontal_overlap && vertical_hit)
        {
            m_ball_y = paddle_rc.top - ball_size;
            m_ball_dy = -m_ball_dy;
        }
    }

    // game over: ball passed paddle
    if (m_ball_y > main_client_height)
    {
        stop_game();
        return;
    }

    update_child_positions();
}

void pong_app::stop_game()
{
    m_game_over = true;
    KillTimer(m_main, timer_id);
}

void pong_app::center_main_window()
{
    RECT rc{};
    GetWindowRect(m_main, &rc);

    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;

    int screen_w = GetSystemMetrics(SM_CXSCREEN);
    int screen_h = GetSystemMetrics(SM_CYSCREEN);

    int x = (screen_w - width) / 2;
    int y = (screen_h - height) / 2;

    SetWindowPos(
        m_main,
        HWND_TOPMOST,
        x,
        y,
        0,
        0,
        SWP_NOSIZE | SWP_SHOWWINDOW
    );
}

LRESULT pong_app::main_window_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    switch (msg)
    {
    case WM_CREATE:
        return 0;

    case WM_MOUSEMOVE:
        if (!m_game_over)
            update_paddle_from_mouse();
        return 0;

    case WM_MOVE:
    case WM_MOVING:
    case WM_WINDOWPOSCHANGED:
        update_child_positions();
        return DefWindowProcW(hwnd, msg, wparam, lparam);

    case WM_TIMER:
        if (wparam == timer_id)
            update_ball();
        return 0;

    case WM_ACTIVATE:
        if (m_paddle_brush)
            DeleteObject(m_paddle_brush);
        m_paddle_brush = CreateSolidBrush(GetSysColor(COLOR_ACTIVECAPTION));
        InvalidateRect(m_paddle, nullptr, TRUE);
        return 0;

    case WM_GETMINMAXINFO:
    {
        auto* mmi = reinterpret_cast<MINMAXINFO*>(lparam);

        RECT rc{ 0, 0, main_client_width, main_client_height };
        DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
        DWORD ex_style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
        AdjustWindowRectEx(&rc, style, FALSE, ex_style);

        int w = rc.right - rc.left;
        int h = rc.bottom - rc.top;

        mmi->ptMinTrackSize.x = w;
        mmi->ptMinTrackSize.y = h;
        mmi->ptMaxTrackSize.x = w;
        mmi->ptMaxTrackSize.y = h;
        return 0;
    }

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (m_ball) DestroyWindow(m_ball);
        if (m_paddle) DestroyWindow(m_paddle);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

int pong_app::run(int show_command)
{
    ShowWindow(m_main, show_command);
    center_main_window();

    ShowWindow(m_ball, SW_SHOWNOACTIVATE);
    ShowWindow(m_paddle, SW_SHOWNOACTIVATE);

    update_child_positions();
    SetTimer(m_main, timer_id, timer_interval_ms, nullptr);

    MSG msg{};
    while (true)
    {
        BOOL result = GetMessageW(&msg, nullptr, 0, 0);
        if (result == 0)
            break;
        if (result == -1)
            return EXIT_FAILURE;

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return EXIT_SUCCESS;
}