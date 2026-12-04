local gui = babet.gui
assert(gui.init())
assert(gui.clearClipboard() == false, "cleared a foreign X11 selection")
local window = assert(gui.window {title = "Babet clipboard probe"})
local entry = assert(gui.entry())
assert(window:add(entry))
local checked = false
assert(window:onKey(function(phase, key)
    if phase == "release" and key == "Escape" then
        assert(gui.clearClipboard() == true, "missed the local copy")
        assert(gui.clearClipboard() == false, "reported an empty selection twice")
        checked = true
        assert(window:close())
    end
    return false
end))
assert(window:show())
assert(entry:grabFocus())
print("REAL_CLIPBOARD_READY")
io.stdout:flush()
assert(gui.run())
assert(checked)
print("REAL_CLIPBOARD_OK")
