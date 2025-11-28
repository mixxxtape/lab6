// Mishyna Daryna K-24 variant 11

#include <iostream>
#include <coroutine>
#include <random>
#include <string>
using namespace std;

struct TurnAwaiter {
    bool* my_turn;
    bool* finished;

    bool await_ready() const noexcept {
        return *finished || *my_turn;
    }

    void await_suspend(coroutine_handle<>) const noexcept {}

    void await_resume() const noexcept {}
};

struct Coroutine {
    struct promise_type {
        Coroutine get_return_object() {
            return Coroutine{
                coroutine_handle<promise_type>::from_promise(*this)
            };
        }
        suspend_always initial_suspend() noexcept { return {}; }
        suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() { terminate(); }
    };

    coroutine_handle<promise_type> h;
    void resume() { h.resume(); }
    bool done() const { return h.done(); }
};

int random_int(int l, int r) {
    static random_device rd;
    static mt19937 gen(rd());
    uniform_int_distribution<> dist(l, r);
    return dist(gen);
}

Coroutine host_coroutine(int& number) {
    cout << "[HOST] Thinking of a number...\n";
    number = random_int(1, 100);
    cout << "[HOST] Number chosen.\n";
    co_return;
}

Coroutine player_coroutine(string name, int& number, int& opponent_last_guess, int& my_last_guess, bool& my_turn, bool& opponent_turn, bool& finished, string& winner)
{
    while (!finished) {

        co_await TurnAwaiter{ &my_turn, &finished };

        if (finished) co_return;

        int guess = random_int(1, 100);
        my_last_guess = guess;

        cout << "[" << name << "] tries: " << guess;

        if (opponent_last_guess != -1)
            cout << "   (saw opponent guess: " << opponent_last_guess << ")";

        cout << "\n";

        if (guess == number) {
            cout << "[" << name << "] guessed number\n";
            winner = name;
            finished = true;
            co_return;
        }

        my_turn = false;
        opponent_turn = true;
    }
    co_return;
}

int main() {
    int number = 0;
    int lastA = -1, lastB = -1;
    bool turnA = true, turnB = false;
    bool finished = false;
    string winner;

    cout << "Guess the number game using 3 coroutines\n\n";

    auto host = host_coroutine(number);
    host.resume();

    auto A = player_coroutine("Player A", number, lastB, lastA,
        turnA, turnB, finished, winner);

    auto B = player_coroutine("Player B", number, lastA, lastB,
        turnB, turnA, finished, winner);

    A.resume();
    B.resume();

    while (!finished) {
        if (turnA) A.resume();
        if (finished) break;
        if (turnB) B.resume();
    }

    cout << "\nWinner: " << winner << "\n";
    cout << "Number: " << number << "\n";
}