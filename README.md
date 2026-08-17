> _"In technical terminology, he's a loon."_  
> — _The Terminator_ (1984)

This is a brilliant DFO algorithm [ARRDE](https://arxiv.org/abs/2511.18429) extracted from [Minion](https://github.com/khoirulmuzakka/Minion).

## Setup

```bash
sudo apt update
sudo apt install libeigen3-dev

git clone https://github.com/aabbtree77/arrdecpp.git
cd arrdecpp

chmod +x get_cec2017.sh
bash get_cec2017.sh

chmod +x build.sh
bash build.sh
```

This will issue harmless warnings ending with `build/test_arrde_f24`:

```bash
...
[100%] Linking CXX executable test_arrde_f24
[100%] Built target test_arrde_f24
```

Run the "script" `test_arrde_f24` which optimizes F24 CEC-2017:

```
chmod +x run.sh
bash run.sh
    10261   best = 2.896145e+03
    20228   best = 2.896145e+03
    30245   best = 2.888436e+03
    40233   best = 2.888436e+03
    50118   best = 2.888436e+03
    ...
    290018   best = 2.803111e+03
    300008   best = 2.557416e+03
    300008   best = 2.557416e+03   (final)
final f = 2.557416e+03   nfev = 300008   time = 1.264161e+00 s
```

## Todo

- [ ] Remove Eigen (ARRDE and CEC need no linear algebra).

- [ ] Tinker with ARRDE.
