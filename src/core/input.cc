#include <chrono>
#include <condition_variable>
#include <cpp-terminal/event.hpp>
#include <cpp-terminal/exception.hpp>
#include <cpp-terminal/input.hpp>
#include <cpp-terminal/options.hpp>
#include <cpp-terminal/terminal.hpp>
#include <cpp-terminal/tty.hpp>
#include <cstdio>
#include <memory>
#include <mutex>
#include <print>
#include <queue>
#include <thread>

#include "app.hh"

using namespace std;

class InputState {
    public:
        mutex lock;
        condition_variable ready;
        queue<InputEvent> events;
        bool running = true;
};

static shared_ptr<InputState> input_state;

static Key map_key(const Term::Key& key) {
    switch (key) {
        case Term::Key::ArrowUp:
        case Term::Key::w:
        case Term::Key::W:
            return Key::Up;
        case Term::Key::ArrowDown:
        case Term::Key::s:
        case Term::Key::S:
            return Key::Down;
        case Term::Key::ArrowLeft:
        case Term::Key::a:
        case Term::Key::A:
            return Key::Left;
        case Term::Key::ArrowRight:
        case Term::Key::d:
        case Term::Key::D:
            return Key::Right;
        case Term::Key::Enter:
        case Term::Key::Ctrl_J:
        case Term::Key::Space:
            return Key::Enter;
        case Term::Key::Backspace:
        case Term::Key::Del:
            return Key::Backspace;
        case Term::Key::Esc:
        case Term::Key::q:
        case Term::Key::Q:
            return Key::Back;
        case Term::Key::n:
        case Term::Key::N:
            return Key::Next;
        case Term::Key::e:
        case Term::Key::E:
            return Key::Admin;
        case Term::Key::Ctrl_C:
            return Key::Quit;
        default:
            return Key::None;
    }
}

static InputEvent read_term_event() {
    try {
        Term::Event event = Term::read_event();
        if (event.type() != Term::Event::Type::Key) {
            return {};
        }

        Term::Key key(event);
        InputEvent result;
        result.key = map_key(key);
        if (key.isunicode() && key.value >= 0x20 && key.value != 0x7F) {
            result.text = key.str();
        }
        return result;
    } catch (const Term::Exception& error) {
        println(stderr, "Terminal input error: {}", error.what());
        InputEvent result;
        result.key = Key::Quit;
        return result;
    }
}

static void read_loop(shared_ptr<InputState> state) {
    for (;;) {
        InputEvent event = read_term_event();
        if (event.key == Key::None && event.text.empty()) {
            continue;
        }

        {
            lock_guard guard(state->lock);
            if (!state->running) {
                return;
            }
            state->events.push(event);
        }
        state->ready.notify_one();
    }
}

InputState* input_init() {
    if (!Term::is_stdin_a_tty() || !Term::is_stdout_a_tty()) {
        return nullptr;
    }

    try {
        Term::terminal.setOptions(Term::Option::Raw, Term::Option::NoSignalKeys);
    } catch (const Term::Exception& error) {
        println(stderr, "Failed to initialize terminal input: {}", error.what());
        return nullptr;
    }

    print(
        "\033[?25l"
        "\033[?1000l\033[?1002l\033[?1003l\033[?1006l\033[?1004l"
    );
    fflush(stdout);

    input_state = make_shared<InputState>();
    thread([state = input_state] { read_loop(state); }).detach();
    return input_state.get();
}

void input_shutdown(InputState* state) {
    if (state == nullptr) {
        return;
    }

    {
        lock_guard guard(state->lock);
        state->running = false;
    }
    state->ready.notify_all();

    try {
        Term::terminal.setOptions(Term::Option::Cooked, Term::Option::SignalKeys);
    } catch (const Term::Exception& error) {
        println(stderr, "Failed to restore terminal input: {}", error.what());
    }

    print("\033[?25h");
    fflush(stdout);
    input_state.reset();
}

InputEvent input_event_for(int timeout_ms) {
    if (input_state == nullptr) {
        return {};
    }

    unique_lock guard(input_state->lock);
    bool ready = input_state->ready.wait_for(guard, chrono::milliseconds(timeout_ms), [&] {
        return !input_state->events.empty() || !input_state->running;
    });
    if (!ready || input_state->events.empty()) {
        return {};
    }

    InputEvent event = input_state->events.front();
    input_state->events.pop();
    return event;
}

InputEvent input_event() {
    if (input_state == nullptr) {
        InputEvent event;
        event.key = Key::Quit;
        return event;
    }

    unique_lock guard(input_state->lock);
    input_state->ready.wait(guard, [&] {
        return !input_state->events.empty() || !input_state->running;
    });
    if (input_state->events.empty()) {
        InputEvent event;
        event.key = Key::Quit;
        return event;
    }

    InputEvent event = input_state->events.front();
    input_state->events.pop();
    return event;
}

Key input_read_for(int timeout_ms) {
    return input_event_for(timeout_ms).key;
}

Key input_read() {
    return input_event().key;
}
