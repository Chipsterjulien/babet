local C, S, work, fixtures = babet.crypto, babet.sqlite, arg[1].."/", arg[2].."/"
local function hex(s) return (s:gsub("..", function(h) return string.char(tonumber(h,16)) end)) end
local function read(p) local f=assert(io.open(p,"rb")); local s=assert(f:read("a")); assert(f:close()); return s end
local function write(p,s) local f=assert(io.open(p,"wb")); assert(f:write(s)); assert(f:close()) end
local function fails(expected,v,e) assert(v==nil and e==expected, tostring(e).." (expected "..expected..")") end
local function raises(f,...) assert(not pcall(f,...), "expected a contract error") end
local function pattern(n)
    local t={}
    for i=0,255 do t[i+1]=string.char(i*7%256) end
    return table.concat(t):rep((n+255)//256):sub(1,n)
end
local key = hex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f")
local other = key:sub(1,31).."!"
local function flip(s,i) return s:sub(1,i-1)..string.char(s:byte(i) ~ 1)..s:sub(i+1) end
assert(#assert(C.randomBytes(32))==32)
assert(assert(C.argon2id("password","somesalt",{iterations=2,parallelism=1}))==
    hex("09316115d5cf24ed5a15a31a3ba326e5cf32edc24702987c02b6566f61913cf7"))
assert(assert(C.argon2id("password","somesalt"))==
    hex("661fefbd6f29bcbc8f4646abc32a9d7a4645bb5c059537f8a5587f31adbecccd"))
assert(C.hkdf(string.rep("\11",22),hex("000102030405060708090a0b0c"),hex("f0f1f2f3f4f5f6f7f8f9"),42)==
    hex("3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865"))
assert(C.hkdf(string.rep("\11",22),"","",42)==
    hex("8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d9d201395faa4b61a96c8"))
assert(C.decrypt(key,hex("0101a0a1a2a3a4a5a6a7a8a9aaaba47d0f4c26ae8e9879ddae0258f0dd8350ed2f072a56"),{aad="note:42"})=="Besace")
assert(C.decrypt(key,hex("0101a0a1a2a3a4a5a6a7a8a9aaab4094364f910401d0dc88b416776f667c"))=="")
for _,c in ipairs({{"empty",""},{"short","Besace","fichier:7"},{"exact",pattern(65536)},{"multi",pattern(150000)}}) do
    assert(C.decryptFromFile(key,fixtures.."stream_v1_"..c[1]..".bin",{aad=c[3]})==c[2])
end
for _,n in ipairs({0,1,65535,65536,65537,131072,150000}) do
    local plain=pattern(n)
    for _,aad in ipairs({"","a\0b"}) do
        local opt={aad=aad}
        local blob=assert(C.encrypt(key,plain,opt))
        assert(C.encrypt(key,plain,opt)~=blob and C.decrypt(key,blob,opt)==plain)
        for _,i in ipairs({3,14,#blob, math.min(15,#blob)}) do
            fails("authentication failed",C.decrypt(key,flip(blob,i),opt))
        end
        fails("authentication failed",C.decrypt(other,blob,opt))
        fails("authentication failed",C.decrypt(key,blob,{aad=aad.."x"}))
        write(work.."plain",plain)
        local overwrite={aad=aad,overwrite=true}
        assert(C.encryptToFile(key,plain,work.."blob",overwrite))
        local first=read(work.."blob")
        assert(C.encryptFile(key,work.."plain",work.."blob",overwrite))
        local second=read(work.."blob")
        assert(first:sub(13,44)~=second:sub(13,44))
        assert(C.isEncryptedFile(work.."blob") and C.isEncryptedFile(work.."plain")==false)
        assert(C.decryptFromFile(key,work.."blob",opt)==plain)
        assert(C.decryptFile(key,work.."blob",work.."restored",overwrite))
        assert(read(work.."restored")==plain)
    end
end
local sample=read(fixtures.."stream_v1_multi.bin")
local record=65536+16
local function reject(corrupt,key2,opts)
    write(work.."bad",corrupt)
    fails("authentication failed",C.decryptFromFile(key2 or key,work.."bad",opts))
    os.remove(work.."absent")
    fails("authentication failed",C.decryptFile(key2 or key,work.."bad",work.."absent",opts))
    assert(not io.open(work.."absent"))
    write(work.."keep","old")
    fails("authentication failed",C.decryptFile(key2 or key,work.."bad",work.."keep",{overwrite=true,aad=opts and opts.aad}))
    assert(read(work.."keep")=="old")
end
reject(flip(sample,13));reject(flip(sample,#sample));reject(sample:sub(1,44+record));reject(sample.."x")
reject(sample:sub(1,44)..sample:sub(45+record,44+2*record)..sample:sub(45,44+record)..sample:sub(45+2*record))
reject(sample,other);reject(sample,key,{aad="different"})
for _,c in ipairs({{flip(sample,1),"invalid format"},{flip(sample,12),"invalid format"},{flip(sample,9),"unsupported version"},{sample:sub(1,59),"invalid format"}}) do
    write(work.."bad",c[1]);fails(c[2],C.decryptFromFile(key,work.."bad"))
end
write(work.."magic","BABETENC\255"); assert(C.isEncryptedFile(work.."magic"))
fails("invalid format",C.decrypt(key,string.rep("x",29)))
fails("unsupported version",C.decrypt(key,string.rep("x",30)))
fails("too large",C.decryptFromFile(key,fixtures.."stream_v1_multi.bin",{max_size=149999}))
assert(C.decryptFromFile(key,fixtures.."stream_v1_empty.bin",{max_size=0})=="")
assert(not C.encryptFile(key,work.."plain",work.."plain",{overwrite=true}))
assert(not C.encryptFile(key,work.."plain",work.."blob"))
assert(babet.getMode(work.."blob")==384)
assert(#assert(C.randomBytes(1048576))==1048576)
raises(C.randomBytes,0);raises(C.randomBytes,1.0);raises(C.encrypt,other:sub(2),"x");raises(C.decrypt,other.."1","")
raises(C.encrypt,key,"",{['aad\0']=true});raises(C.argon2id,"p","somesalt",{memory=8,parallelism=2})
raises(C.argon2id,"p","somesalt",{iterations=101});raises(C.encryptToFile,key,"",work.."unused",{overwrite=1})
assert(C.decrypt(key,assert(C.encrypt(key,"s",setmetatable({},{__index=function() error("metamethod") end}))))=="s")
local jobs={}
for i=1,2 do
    jobs[i]=assert(babet.workers.spawn([[
        local a=worker.args
        local k=assert(babet.crypto.argon2id("p\0w","salt\0bin",{memory=32,iterations=1,parallelism=2}))
        assert(babet.crypto.encryptFile(k,a[1],a[2]))
        return (k:gsub(".",function(b) return ("%02x"):format(b:byte()) end))
    ]],{work.."plain",work.."worker"..i}))
end
local k=assert(C.argon2id("p\0w","salt\0bin",{memory=32,iterations=1,parallelism=2}))
for i,job in ipairs(jobs) do
    local ok,v=job:join()
    assert(ok and hex(v)==k,tostring(v))
    assert(C.decryptFromFile(k,work.."worker"..i)==read(work.."plain"))
end
print("[PASS] crypto vectors, streams, atomicity and concurrent workers")

local caps=S.encryption
assert(caps.library=="SQLite3 Multiple Ciphers" and caps.version=="2.5.1")
assert(table.concat(caps.ciphers,","):find("sqlcipher",1,true))
local marker="BESACE_PRIVATE_ROW_0123456789"
local dbfile=work.."db"
local connections = {}
table.insert(connections, S.open(dbfile, {key=key, wal=true}))
local db = assert(connections[1])
local function temp_store(connection)
    local rows = assert(connection:query("PRAGMA temp_store"))
    local mode = assert(rows()).temp_store
    assert(rows:close())
    return mode
end
assert(temp_store(db) == 2, "keyed connections must keep temporary data in memory")
local independent = assert(S.open(":memory:"))
assert(temp_store(independent) == 0, "unkeyed connections keep the SQLite default")
assert(independent:close())
assert(db:exec("CREATE TABLE t(v TEXT)"))
assert(db:exec("INSERT INTO t VALUES (?)",{marker}))
assert(not read(dbfile):find(marker,1,true) and read(dbfile):sub(1,15)~="SQLite format 3")
local wal=read(dbfile.."-wal");assert(#wal>32 and not wal:find(marker,1,true))
local function checkrow(d)
    local it=assert(d:query("SELECT v FROM t"))
    assert(it().v==marker); assert(it:close())
end
for i,backupkey in ipairs({key,other}) do
    local path=work.."backup"..i
    assert(db:backup(path,{key=backupkey}))
    local b=assert(S.open(path,{readonly=true,key=backupkey}));checkrow(b)
    assert(not b:exec("DELETE FROM t"));assert(b:close())
    fails("sqlite.open: wrong key or not an encrypted database",S.open(path,{key=flip(backupkey,32)}))
end
fails("sqlite.backup: the source database is encrypted; pass opts.key",db:backup(work.."nocopy"))
assert(not io.open(work.."nocopy"))
assert(db:close())
local readonly=assert(S.open(dbfile,{readonly=true,key=key})); checkrow(readonly);assert(temp_store(readonly)==2);assert(readonly:close())
fails("sqlite.open: wrong key or not an encrypted database",S.open(dbfile,{key=other}))
fails("sqlite.open: wrong key or not an encrypted database",S.open(dbfile,{key=other,wal=true}))
local locked=assert(S.open(dbfile));assert(not locked:query("SELECT v FROM t"));assert(locked:close())
raises(S.open,dbfile,{cipher="chacha20"});raises(S.open,dbfile,{key=""})
raises(S.open,dbfile,{key=42});raises(S.open,":memory:",{key=key})
local v,e=S.open(work.."unknown",{key=key,cipher="unknown"});assert(not v and e:find("unknown cipher"))
local pf=work.."migration"
db=assert(S.open(pf,{wal=true}))
assert(db:exec("CREATE TABLE t(v TEXT)")); assert(db:exec("INSERT INTO t VALUES (?)",{marker}))
raises(db.rekey,db,true);raises(db.rekey,db,"");raises(db.rekey,db,key,{typo=true})
assert(not db:rekey(key))
local ok,err=db:backup(work.."nocopy",{key=key});assert(not ok and err:find("rekey"));assert(not io.open(work.."nocopy"))
assert(db:backup(work.."plaincopy"));assert(db:exec("PRAGMA journal_mode=DELETE"))
-- Rekeying an existing plaintext connection must preserve its live TEMP objects.
assert(db:exec("CREATE TEMP TABLE pending(id INTEGER)"))
assert(db:exec("INSERT INTO pending VALUES(7)"))
assert(db:rekey(key));assert(temp_store(db)==0)
local pending = assert(db:query("SELECT id FROM pending"))
assert(pending().id==7);assert(pending:close());assert(db:close())
db=assert(S.open(pf,{key=key}));checkrow(db)
assert(db:rekey(other));assert(db:close())
fails("sqlite.open: wrong key or not an encrypted database",S.open(pf,{key=key}))
db=assert(S.open(pf,{key=other}));checkrow(db);assert(db:rekey(false));assert(db:close())
db=assert(S.open(pf));checkrow(db);assert(db:close())
db=assert(S.open(work.."cipher",{key=key,cipher="sqlcipher"}))
assert(db:exec("CREATE TABLE t(v TEXT)"));assert(db:close())
db=assert(S.open(work.."cipher",{key=key,cipher="sqlcipher",readonly=true}));assert(db:close())
fails("sqlite.open: wrong key or not an encrypted database",S.open(work.."cipher",{key=key}))
for _,from in ipairs({"chacha20","sqlcipher"}) do
    local to = from=="chacha20" and "sqlcipher" or "chacha20"
    local src, dst = work.."cross-"..from, work.."backup-"..to
    db=assert(S.open(src,{key=key,cipher=from,wal=true}))
    assert(db:exec("CREATE TABLE t(v TEXT)"));assert(db:exec("INSERT INTO t VALUES (?)",{marker}))
    -- This blob spans reserved-byte boundaries on many pages.
    assert(db:exec("CREATE TABLE large(b BLOB)"));assert(db:exec("INSERT INTO large VALUES(?)",{S.blob(pattern(50000))}))
    local inherited = work.."inherited-"..from
    assert(db:backup(inherited,{key=other}))
    local same = assert(S.open(inherited,{key=other,cipher=from,readonly=true}))
    checkrow(same);assert(same:close())
    fails("sqlite.open: wrong key or not an encrypted database",S.open(inherited,{key=other,cipher=to}))
    assert(db:backup(dst,{key=other,cipher=to}))
    local copy=assert(S.open(dst,{key=other,cipher=to,readonly=true}));checkrow(copy)
    local it=assert(copy:query("SELECT length(b) AS n, hex(b) AS hex FROM large"))
    local row=assert(it());assert(row.n==50000 and hex(row.hex)==pattern(50000));assert(it:close());assert(copy:close())
    assert(db:rekey(other));assert(db:close())
    db=assert(S.open(src,{key=other,cipher=from}));checkrow(db)
    assert(db:rekey(false));assert(db:close());db=assert(S.open(src));checkrow(db);assert(db:close())
end
print("[PASS] SQLite3MC binary keys, WAL, readonly, backup and rekey")
