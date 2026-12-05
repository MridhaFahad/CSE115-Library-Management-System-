# Library Management System in C
A consolidated CSE115 console project with book and member management, search, sorting, borrowing, returning and reviews. See [report](docs/report.pdf) and [credits](CREDITS.md).

## Run
Install GCC (MinGW-w64 on Windows). Open a terminal in this folder.
```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror library.c -o library
export LMS_ADMIN_PASSWORD='choose-your-own-password'
./library
```
Windows PowerShell:
```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror library.c -o library.exe
$env:LMS_ADMIN_PASSWORD = 'choose-your-own-password'
.\library.exe
```
Use Admin login to add books and members. Member login uses the registered ID and exact name (demonstration only, not secure authentication). Password input is visible. Book IDs are local identifiers, not validated ISBNs. Each member can borrow at most ten distinct books. Quantity is total copies; availability is derived from active loans. Deletion is blocked while loans exist and removes associated reviews. Data is saved after each successful change to `library.db` in the working directory. Back it up when the application is closed. Do not use multiple instances simultaneously. Binary storage is local to the compiler/platform ABI; it is not portable across architectures. No legacy data is imported because the supplied records are malformed. Start with a clean database.

## Tests
`python tests/test.py ./library` (on Windows use `library.exe`). Tests use temporary directories. CI builds and tests on Linux and Windows when pushed. The report is generated from `docs/report.tex` using pdfLaTeX (twice for contents).

## Limitations
Educational single-process application; no real member passwords, encrypted storage, due dates, fines or crash-durable transaction guarantees. Do not store sensitive real member information. No license is asserted for the supplied source; confirm permission before publishing.
