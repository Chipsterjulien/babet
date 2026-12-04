local d=arg[1].."/"
local f=assert(io.open(d.."plain","rb"));local plain=f:read("a");f:close()
local key=""
for b=0,31 do key=key..string.char(b) end
for _,size in ipairs({"12","24"}) do assert(babet.crypto.decryptFromFile(key,d..size)==plain) end
