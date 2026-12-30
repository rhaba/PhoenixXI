# Rag's LuAshitacast profiles (third party, unmodified)

The LuAshitacast page's **Use Rag's profile for <JOB>** copies one of these into your character folder
(`<Ashita>\config\addons\luashitacast\<Name>_<id>\`) with the `common\` files the profiles load. It ships under
`<Ashita>\resources\farplaneui\luashitacast\rag\` with the rest of `assets\`.

| Files | Source | Licence |
|---|---|---|
| `<JOB>.lua` (18 jobs, from `Rag_5040\`), `common\*.lua` (8 files), `docs\*.md` | [yzyii/luashitacast](https://github.com/yzyii/luashitacast), commit in `.sha` | MIT, yzyii (`LICENSE`) |

Left out: `common\changelog.md` and `.gitignore`. The profiles were written for HorizonXI (75 era); gear that only
exists there has to be commented out on other servers. Their own instructions are in `docs\README.md` and
`docs\New-User.md`.

How FarplaneUI installs them (`src\lacfiles.cpp` PlanCommon, `src\modules\mod_luashitacast.cpp`):

- The job file is copied as `<JOB>.lua`, unchanged, with the same backup and second click as the starter when it
  replaces a profile.
- The profiles load `common\...` through `gFunc.LoadFile`, which looks in the character folder first and then in
  `config\addons\luashitacast\`. Each `common\` file goes into the character folder unless you have it already
  (yours is kept, edited or not) or have one in `config\addons\luashitacast\common\` (a copy in your folder would
  hide that one).
- In the copies it writes, FarplaneUI sets `i_can_read_and_follow_instructions_test = true` in `gcinclude-rag.lua`,
  `gcmage.lua` and `gcmelee.lua`, which stops the profiles' reminder messages. The files here keep upstream's `false`.

The files here stay as upstream has them, byte for byte (`.gitattributes` keeps git from changing their line
endings). Do not edit them. To update, download the repository again at a newer commit, check each file's blob hash
against that commit's tree, write the commit to `.sha`, and run `ctest -R "lacscripts|lacfiles"`.
