#pragma once
#include <string>

// ---- safe keyboard input (definitions live in input.cpp) ----

// Shows 'prompt', reads one WHOLE line (spaces and blanks included) into 'out'.
// Returns false if the input has ended (Ctrl+Z / Ctrl+D), so loops can stop.
bool readLine(const std::string& prompt, std::string& out);

// Asks "Choose an option:" and reads a menu number.
//   returns 1..maxChoice  a good choice
//   returns 0             bad input (a message was already printed) -> ask again
//   returns -1            input ended
int readMenuChoice(int maxChoice);
