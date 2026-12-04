local d, C = arg[1].."/", babet.crypto
local k = string.rep("k", 32)
assert(not C.encryptFile(k,d.."plain",d.."alias",{overwrite=true}))
assert(not C.encryptFile(k,d.."plain",d.."link",{overwrite=true}))
assert(not C.encryptFile(k,d,d.."folder"))
local function io_failure(name, path, ...)
    local value, err = C[name](...)
    assert(value == nil and err:find("babet.crypto."..name..":", 1, true) and err:find(path, 1, true), err)
end
io_failure("decryptFile", d.."absent", k, d.."absent", d.."new")
io_failure("decryptFromFile", d.."absent", k, d.."absent")
io_failure("isEncryptedFile", d.."absent", d.."absent")
assert(C.encryptFile(k,d.."link",d.."new",{permissions=416}))
assert(babet.getMode(d.."new")==416)
io_failure("encryptFile", d.."new", k, d.."plain", d.."new")
io_failure("encryptToFile", d.."new", k, "data", d.."new")
for _, name in ipairs({"encrypt", "decrypt", "encryptFile", "decryptFile", "encryptToFile", "decryptFromFile"}) do
    local argc = (name == "encryptFile" or name == "decryptFile" or name == "encryptToFile") and 3 or 2
    for _, bad_key in ipairs({123, "bad"}) do
        local args = {bad_key, d.."plain", d.."new"}
        local ok, err = pcall(C[name], table.unpack(args, 1, argc))
        assert(not ok and err:find("babet.crypto."..name..": key must be a 32-byte string", 1, true), err)
    end
end
assert(#assert(C.decryptFromFile(k,d.."new"))==150000)
-- procfs reports size zero for this regular file. The writer discovers EOF
-- from the data stream, including when the final chunk is exactly full.
local status=io.open("/proc/self/status","rb")
if status then
    status:close()
    assert(C.encryptFile(k,"/proc/self/status",d.."proc"))
    assert(assert(C.decryptFromFile(k,d.."proc")):find("Name:",1,true))
end
