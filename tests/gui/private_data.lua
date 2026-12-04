local g=babet.gui
local v,e=g.clearClipboard();assert(v==nil and e)
assert(g.init())
assert(g.clearClipboard()==(arg[1]~="0"))
assert(g.clearClipboard()==false)
v,e=g.entry{password=true};assert(v==nil and e=="unsupported")
v,e=g.picture{data="image"};assert(v==nil and e=="unsupported")
local p=assert(g.picture());v,e=p:setData("x");assert(v==nil and e=="unsupported")
