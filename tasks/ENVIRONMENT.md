## Environment

- The compiler lives in a Linux container. Prefix commands with `./dk` to run them there
  (the current directory is mounted), e.g. `./dk g++ ... main.cpp -o main` and `./dk ./main`.
- `g++` in the container is GCC trunk (17.0.0, snapshot 20261220), which implements C++26
  reflection. There is no other compiler and no internet access.
- Work only in the current directory. When you are done, the files named in the task must
  exist and compile; a hidden test will include/compile them.
