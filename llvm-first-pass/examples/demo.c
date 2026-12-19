// 拿真的 C 程式試 pass：
//   clang -O0 -Xclang -disable-O0-optnone -S -emit-llvm demo.c -o demo.ll
//   opt -load-pass-plugin ../../build/lib/HelloWorld.so -passes=hello-world -disable-output demo.ll
int square(int x) { return x * x; }

int sum_to(int n) {
  int s = 0;
  for (int i = 1; i <= n; ++i)
    s += i;
  return s;
}

int main(void) { return square(3) + sum_to(10); }
