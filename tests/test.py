import os, subprocess, tempfile, pathlib, sys
exe = pathlib.Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as d:
    def run(lines, expected, code=0):
        p = subprocess.run([str(exe)], input='\n'.join(map(str,lines))+'\n', text=True, capture_output=True, cwd=d, env={**os.environ,'LMS_ADMIN_PASSWORD':'test-only'}, timeout=10)
        assert p.returncode == code, p.stderr
        for item in expected: assert item in p.stdout+p.stderr, (item,p.stdout,p.stderr)
    run([1,'bad',1,'test-only',4,1,20,'C Programming','Author One',1,1,10,'Data Structures','Author Two',2,1,20,6,101,'Alice Example','alice@example.invalid',6,102,'Bob Example','bob@example.invalid',14,0,0],['Login failed','No books found','Book added','Duplicate ID','Member added','Books sorted'])
    run([2,101,'Alice Example',3,20,3,20,6,20,'Very useful',5,0,2,102,'Bob Example',3,20,4,20,0,0],['Book borrowed','Loan unavailable','Review saved','available 0/1','No matching loan'])
    run([1,'test-only',3,20,8,101,2,20,'New Title','Author One',0,1,13,0,0],['Active loans prevent deletion','Invalid number','Book updated','New Title'])
    run([2,101,'Alice Example',4,20,4,20,7,0,1,'test-only',5,'new title',10,'Alice',3,20,8,101,4,9,0,0],['Book returned','No matching loan','Very useful','New Title','Alice Example','Book deleted','Member deleted','Data Structures'])
    run([1,'test-only','bad',4,0,0],['Invalid number','Data Structures'])
    pathlib.Path(d,'library.db').write_bytes(b'broken')
    run([],['Cannot load database'],1)
print('PASS: six process-level scenarios (authentication, CRUD, search, sort, loans, reviews, persistence, validation, corrupt database)')
