# custom-shell
Here’s a **single README.md content** that you can copy and paste directly:

```markdown
# Custom Shell

A simple **Unix-like shell** implemented in C++ supporting basic commands, pipelines, background execution, and I/O redirection.

---

## Project Structure

```

custom_shell/
│
├── main.cpp       # Main shell loop and built-in command implementations
├── executor.cpp   # Command execution logic (handles pipelines, I/O redirection, background processes)
├── executor.h     # Declaration for execute_command()

````

---

## Features

### Built-in Commands
- `exit` → Exit the shell
- `cd [directory]` → Change directory
- `pwd` → Print working directory
- `clear` → Clear the screen
- `help` → Show help menu
- `env` → Display environment variables
- `set VAR VALUE` → Set environment variable
- `unset VAR` → Unset environment variable
- `history` → Show command history
- `!!` → Execute the last command
- `!n` → Execute the nth command from history

### External Command Execution
- Executes Linux commands using `execvp()`
- Supports **background execution** with `&`

### Pipelines
- Supports multiple commands connected by `|`
- Example:
  ```bash
  ls -l | grep ".cpp" | sort
````

### I/O Redirection

* Output redirection:

  * `>` → overwrite file
  * `>>` → append to file
* Input redirection:

  * `<` → read from file
* Example:

  ```bash
  cat file.txt | grep "main" > output.txt
  ```

### Quote-aware Tokenization

* Handles commands with quoted strings correctly:

  ```bash
  echo "Hello World"
  ```

---

## Compilation

Navigate to the `custom_shell` folder:

```bash
cd path/to/custom_shell
```

Compile using `g++`:

```bash
g++ main.cpp executor.cpp -o mysh
```

Run the shell:

```bash
./mysh
```

---

## Usage Examples

```bash
mysh> pwd
/home/user/custom_shell

mysh> ls -l | grep ".cpp" > cpp_files.txt

mysh> echo "Hello Custom Shell"

mysh> history
1  pwd
2  ls -l | grep ".cpp" > cpp_files.txt
3  echo "Hello Custom Shell"

mysh> !!
echo "Hello Custom Shell"

mysh> sleep 5 &
[Background PID running]
```

---

## Notes

* Background commands print `[Background PID running]`.
* Pipelines and I/O redirection are fully supported.
* The shell maintains a **history of executed commands**.
* Built-in commands are implemented in `main.cpp`.
* External commands and pipelines are handled in `executor.cpp`.

---

## Dependencies

* Standard C++ libraries: `<iostream>`, `<vector>`, `<string>`, `<unistd.h>`, `<sys/wait.h>`, `<fcntl.h>`, `<cstring>`, `<cstdlib>`.
* Unix-like environment (Linux, macOS).

---

## License

MIT License

```

This is **ready to copy and paste** as `README.md`.  

If you want, I can also **add badges, terminal icons, and formatting** to make it **look more professional on GitHub**. Do you want me to do that?
```
