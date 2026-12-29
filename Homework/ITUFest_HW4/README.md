# İTÜ Fest | BLG223E
Read ITU_Fest.pdf. Edit only fest.c. The starter compiles but the first incomplete stage will fail its tests.

```sh
make
make check
./fest < tests/fest.fest > schedule.c
cc -std=c11 schedule.c -o schedule
./schedule
```

Without Make, run the same checks and concert reward from the ITUFest directory.

```sh
(
  set -e
  cc -std=c11 -I. -DSOURCE='"fest.c"' tests/unit.c -o unit
  ./unit
  cc -std=c11 fest.c -o fest
  sh tests/check.sh
  sh tests/encore.sh
)
```

On macOS, if the linker reports an unknown architecture in MacOSX27.0.sdk and MacOSX15.4.sdk is installed, run `export SDKROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX15.4.sdk` in the same terminal and retry.

When all checks pass, `make check` opens a concert performance by the sample lineup’s opening act in your default browser. On a machine without a desktop, the runner prints the video URL after the checks pass.
