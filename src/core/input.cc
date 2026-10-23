#include <cpp-terminal/event.hpp>
#include <cpp-terminal/exception.hpp>
#include <cpp-terminal/input.hpp>
#include <cpp-terminal/options.hpp>
#include <cpp-terminal/terminal.hpp>
#include <cpp-terminal/tty.hpp>
#include <print>

#include "app.hh"

using namespace std;

class InputState {};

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

    print("\033[?25l");
    return new InputState{};
}

void input_shutdown(InputState* state) {
    if (state == nullptr) {
        return;
    }

    try {
        Term::terminal.setOptions(Term::Option::Cooked, Term::Option::SignalKeys);
    } catch (const Term::Exception& error) {
        println(stderr, "Failed to restore terminal input: {}", error.what());
    }

    print("\033[?25h");
    delete state;
}

Key input_read() {
    try {
        Term::Event event = Term::read_event();
        if (event.type() != Term::Event::Type::Key) {
            return Key::None;
        }
        return map_key(Term::Key(event));
    } catch (const Term::Exception& error) {
        println(stderr, "Terminal input error: {}", error.what());
        return Key::Quit;
    }
}
