# B3: with nvim installed, a headless nvim in a session loads huewire.lua
# on a rendered palette with no error: the palette's highlights and
# terminal colours are set, `:colorscheme huewire` stays, it watches
# <XDG_CACHE_HOME>/huewire/ and reloads on nvim-stamp (not on another file),
# a pair follows 'background', a tier-1 port that is not installed falls
# back to huewire, and a missing palette only warns "run `huewire set`".
# The palette is gcs's (gcs_ref.py render nvim): core/nvim's equals it but
# for its first line and version (core/nvim B1). core/nvimdata/CONTRACT.md
set -u
. "$HW_TESTLIB/session.sh"
hw_need_gcs
command -v nvim >/dev/null || hw_skip "nvim is not installed"
hw_session
root=$(cd "$(dirname "$0")/../../.." && pwd)
[ -f "$root/core/nvimdata/huewire.lua" ] || {
	echo "FAIL: core/nvimdata/huewire.lua is missing"
	exit 1
}
nv=$XDG_CONFIG_HOME/nvim
mkdir -p "$nv/lua" "$nv/colors"
cp "$root/core/nvimdata/huewire.lua" "$nv/colors/huewire.lua"

# render <theme> <file>: gcs's nvim palette for <theme> (accent blue)
render() {
	local out=$HW_SESSION/render.$RANDOM
	if ! "${PYTHON3:-python3}" -I "$HW_TESTLIB/gcs_ref.py" render nvim blue \
		"$HOME" "$out" "$1"; then
		echo "FAIL: gcs_ref.py could not render nvim for '$1'"
		exit 1
	fi
	cp "$out/.config/nvim/lua/ghostty_palette.lua" "$2"
}

cat >"$HW_SESSION/check.lua" <<'EOF'
local case = vim.env.NT_CASE
local fails = {}
local notes = {}
local function fail(m) fails[#fails + 1] = m end
vim.notify = function(msg, lvl) notes[#notes + 1] = { msg = msg, lvl = lvl } end
local function hex(n) return n and string.format("#%06x", n) or "none" end
local function normal()
  local h = vim.api.nvim_get_hl(0, { name = "Normal" })
  return hex(h.fg) .. "/" .. hex(h.bg)
end
local function palette()
  package.loaded["huewire_palette"] = nil
  return dofile(vim.env.NT_PALETTE)
end
local function want(side)
  local V = palette().variants[side]
  return V.hl.Normal.fg:lower() .. "/" .. V.hl.Normal.bg:lower(), V
end
local function wait(ms, cond) return vim.wait(ms, cond or function() return false end, 20) end
local function load(check_err)
  vim.v.errmsg = ""
  local ok, err = pcall(vim.cmd.colorscheme, "huewire")
  if not ok then fail("colorscheme huewire: " .. tostring(err)) end
  wait(300)
  if check_err and vim.v.errmsg ~= "" then fail("v:errmsg: " .. vim.v.errmsg) end
end
local function expect(side, label)
  local w, V = want(side)
  if normal() ~= w then fail(label .. ": Normal is " .. normal() .. ", want " .. w) end
  if vim.g.terminal_color_0 ~= V.terminal[1] or vim.g.terminal_color_15 ~= V.terminal[16] then
    fail(label .. ": terminal colours are not the palette's")
  end
  if vim.g.colors_name ~= "huewire" then
    fail(label .. ": colors_name is " .. tostring(vim.g.colors_name))
  end
end
local cache = vim.env.XDG_CACHE_HOME .. "/huewire"
local function touch(name, text)
  local f = assert(io.open(cache .. "/" .. name, "w"))
  f:write(text)
  f:close()
end

local function main()
if case == "single" then
  load(true)
  expect("single", "single")
  if vim.g.huewire_managed ~= true then fail("vim.g.huewire_managed is not true") end
  if vim.g.huewire_watching ~= true then fail("vim.g.huewire_watching is not true") end
  if vim.g.huewire_loading ~= false then fail("vim.g.huewire_loading is not false") end
  local ok, au = pcall(vim.api.nvim_get_autocmds, { group = "huewire" })
  if not ok or #au == 0 then fail("no autocommands in augroup huewire") end
  if vim.fn.isdirectory(cache) ~= 1 then fail("it made no " .. cache) end
  for _, n in ipairs(notes) do fail("it notified: " .. n.msg) end
  -- a new palette: another file in the folder changes nothing, nvim-stamp reloads
  local before = normal()
  local f = assert(io.open(vim.env.NT_PALETTE, "w"))
  f:write(assert(io.open(vim.env.NT_PALETTE2)):read("a"))
  f:close()
  local after = want("single")
  if after == before then fail("test: the second palette has the same Normal") end
  touch("scheme.json", "{}\n")
  wait(800)
  if normal() ~= before then fail("writing scheme.json reloaded it") end
  touch("nvim-stamp", "0123456789abcdef\n")
  if not wait(3000, function() return normal() == after end) then
    fail("writing nvim-stamp did not reload it: Normal " .. normal() .. ", want " .. after)
  end
elseif case == "pair" then
  vim.o.background = "light"
  load(true)
  expect("light", "pair, light")
  vim.o.background = "dark"
  wait(500)
  expect("dark", "pair, dark")
  if vim.v.errmsg ~= "" then fail("v:errmsg: " .. vim.v.errmsg) end
elseif case == "tier1" then
  load(false)
  wait(500)
  expect("single", "tier-1 port not installed")
elseif case == "missing" then
  load(true)
  local warned = false
  for _, n in ipairs(notes) do
    if n.msg:find("run `huewire set`", 1, true) and n.lvl == vim.log.levels.WARN then
      warned = true
    end
  end
  if not warned then fail("no warning saying run `huewire set`") end
end
end

local ok, err = xpcall(main, debug.traceback)
if not ok then fail("the check stopped: " .. tostring(err)) end

for _, m in ipairs(fails) do io.stderr:write("FAIL: " .. case .. ": " .. m .. "\n") end
vim.cmd(#fails == 0 and "qall!" or "cquit 1")
EOF

pal=$nv/lua/huewire_palette.lua
fail=0
# run <case>: the check in a fresh headless nvim
run() {
	if ! NT_CASE=$1 NT_PALETTE=$pal NT_PALETTE2=$HW_SESSION/second.lua \
		timeout 60 nvim --headless -u NONE -i NONE -n \
		--cmd "set rtp^=$nv" -c "luafile $HW_SESSION/check.lua" \
		</dev/null 2>&1; then
		echo "FAIL: case $1 (above)"
		fail=1
	fi
}

render "Catppuccin Mocha" "$pal"
render "Dracula" "$HW_SESSION/second.lua"
run single
rm -rf "$XDG_CACHE_HOME/huewire"
render "light:Catppuccin Latte,dark:Catppuccin Mocha" "$pal"
run pair
render "TokyoNight Night" "$pal"
grep -q 'tier1 = function' "$pal" || {
	echo "FAIL: test: gcs gave TokyoNight Night no tier-1 port"
	fail=1
}
run tier1
rm -f "$pal"
run missing
exit $fail
