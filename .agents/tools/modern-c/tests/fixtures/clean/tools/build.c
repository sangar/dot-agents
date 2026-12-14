static const char *const FLAGS[] = {
    "-std=c23", "-Wall", "-Wextra", "-Werror", "-Wconversion", "-Wshadow",
};
static const char *const DEBUG_FLAGS[] = { "-fsanitize=address,undefined", "-fno-omit-frame-pointer" };

int main(void) { return 0; }
