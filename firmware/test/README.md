# Tests on the PC

No board needed. From the top folder of the repository:

```sh
cc -Wall -Wextra -I firmware/test/stub -I firmware/main firmware/test/test_slcan.c firmware/main/slcan.c -o t && ./t
cc -Wall -Wextra -I firmware/test/stub -I firmware/main firmware/test/test_car.c firmware/main/car.c -o t && ./t
```
