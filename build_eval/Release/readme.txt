TRC20 Address Generator - GPU Accelerated

Usage: trc20tools.exe [options]

Options:
  -p, --prefix <prefix>    Address prefix (e.g., T, T1, T12)
  -s, --suffix <suffix>    Address suffix (e.g., 555555, 888888)
  -r, --rule <rule>        Match rule (format: prefix:suffix or prefix::pattern)
                           Examples: T:555555, T1:888888, T1::T12
  -n, --count <num>        Batch count - generate multiple addresses (default: 1)
  -t, --threads <num>      GPU thread count (default: auto)
  -d, --device <ID>        GPU device ID (default: 0)
  -o, --output <file>      Output file for addresses (default: trc20_addresses_<prefix>.txt)
  -h, --help               Show this help message



H:\code\trc20tools\build\Release\trc20tools.exe -n 10000 -o trc20_addresses_10000.txt


生成尾数KKKKK的钱包地址：

trc20tools.exe -s KKKKK -n 1 -o trc20_addresses_KKKKK.txt

trc20tools.exe -s 888888 -n 1 -o trc20_addresses_888888.txt

trc20tools.exe -s trxhex -n 1 -o trc20_addresses_trxhex.txt

