#!/usr/bin/env bash
# Free games and test programs for the older consoles and computers, for scripts/test_cores.sh and for trying the launcher: at
# least one for each machine that has one. Their own authors give them out at these addresses; nothing here is a commercial game, and
# none of it is in this repository or in the package. A file is kept only when its SHA-256 is the one written here.
#   bash scripts/get_free_games.sh "/a/new/folder"
# Git Bash or MSYS2. About 30 MB are fetched.
# In "bios" is a free BIOS for the ColecoVision (ColecoJam, MIT licence), so that its games can be tried without the
# maker's. The Vectrex has no free one: its games wait for the tester's own file (scripts/test_cores.sh, BIOS=).
# Game & Watch has no game here: the ones there are copy handhelds that were sold.
set -euo pipefail
die() { echo "STOP: $*" >&2; exit 1; }
to=${1:-}
[[ -n $to ]] || { sed -n 2,7p "$0"; exit 2; }
[[ ! -e $to ]] || die "Name a new folder: $to is there already."
mkdir -p "$to"; to=$(cd "$to" && pwd)
tar="$(cygpath -u "${SYSTEMROOT:-C:/Windows}")/System32/tar.exe"   # (it opens ZIPs)
raw=https://raw.githubusercontent.com git=https://github.com small=http://inufuto.web.fc2.com
pvs=5fefc66470e28f22d59c84bd4a4dcef34f327f0c6c41b40c7f1d67b0007665ca,$git/alekmaul/pvsneslib/releases/download/4.8.0/pvsneslib_480_64b_windows_release.zip,pvsneslib/snes-examples/bin

# place | SHA-256 of what is fetched , its address , the file that is taken out of it ("": as it is)
games="
nes/Nova the Squirrel.nes|e4780e90b9d1587489bfb797d2ca395be21371ea9262fa9f87f99324ec6960ab,$git/NovaSquirrel/NovaTheSquirrel/releases/download/v1.0.6a/nova.nes
nes/Thwaite.nes|a2df24d9c9f72e56c2fdc4c703becc47a5700ad0158da8208247635ebeb3779c,$git/pinobatch/thwaite-nes/releases/download/v0.04/thwaite.nes
snes/Castle Platformer.zip|e75da7af6f3a1bd10c21cf4324d0c4321271ce3b9ef3408b2dc2db9cb05f9159,$git/undisbeliever/castle_platformer/releases/download/v1.04/Castle.Platformer.v1.04.zip
snes/Dizworld.sfc|a6dc92323fd7c574ba7235da141693ac791fe54b8f9c1eaf0fa8cfa63fc5a511,$raw/bbbradsmith/SNES_stuff/HEAD/dizworld/dizworld.sfc
snes/Two Ship.sfc|98ff5b7b500fe4a93a481bcca510437597eef35fec49d4ec9dd9e8a6f5596076,$raw/bbbradsmith/SNES_stuff/HEAD/twoship/twoship.sfc
snes/Controller Test.sfc|48432413b80863ed884ba76a2892f6eda2277ea5349e8ef13347f70b9aa98983,$raw/bbbradsmith/SNES_stuff/HEAD/ctrltest/ctrltest.sfc
snes/Breakout.sfc|$pvs/breakout.sfc
snes/Music.sfc|$pvs/music.sfc
snes/Effects and Music.sfc|$pvs/effectsandmusic.sfc
snes/Five Players.sfc|$pvs/multiplay5.sfc
snes/Battery.sfc|$pvs/sram.sfc
snes/Mode 7.sfc|$pvs/Mode7Perspective.sfc
gb/Libbet and the Magic Floor.gb|3607412031c8287cf878299ce96e581e85b852dde703806343b95576fa3ff1a9,$git/pinobatch/libbet/releases/download/v0.08/libbet.gb
gbc/uCity.gbc|9422ee2ca7b7ea1d46b58b2a429fff3f354dfd3e732dee1e7ae6220f148ce6e0,$git/AntonioND/ucity/releases/download/v1.3/ucity.gbc
gba/Celeste Classic.gba|4463620519f9c60a435ef0a6fa2cca123409380881fb0d00c63f2daed0c4f85b,$git/JeffRuLz/Celeste-Classic-GBA/releases/download/v1.2/Celeste.Classic.v1.2.Homebrew.gba
md/Miniplanets.bin|e8aee1b9fedca87b638a7624709d7f6e1a2aff8a5222083346d1cd63963acbe7,$raw/sikthehedgehog/miniplanets/HEAD/Miniplanets%20REMIX%20Ver%20(REV04).bin
md/Speedrun Tower.zip|45df34675e94b34e04636b0382feec5ae503c4093b28a7cdc0f6e5a0cf5d531d,$git/huguesjohnson/speedrun-tower/releases/download/SG-1.0/SpeedrunTower.zip
sms/Cracky.sms|7398e8a61ceb64f9b39ed2d5b9dcbbe13286add95ff8cfd97656de8b6c650317,$small/8bit/sms/cracky_rom.zip,cracky.rom
sms/Mazy 2.sms|8e2be6274886e210711a4c1f71cbf17f77cffaaf968b4ca956c1e3831b2eab42,$small/8bit/sms/mazy2_rom.zip,mazy2.rom
sg1000/Cracky.sg|3045280beef56f79f8a384d351ce33ae80cd5a1252dc80b68cfc13e6cf2df911,$small/8bit/sc3000/cracky_rom.zip,cracky.rom
sg1000/Mazy 2.sg|6d3b9497a1b5f5c8230953fd7ccf1b37c65fb35214c2415c9540ecb561d75ab0,$small/8bit/sc3000/mazy2_rom.zip,mazy2.rom
gg/Cracky.zip|8be54c75844f03bf6d5de0386878d585688a99cd6d8fee86608b1021902a38ca,$small/8bit/gg/cracky_bin.zip
gg/Mazy 2.zip|020c4e72c2e7e6ea944eb5af5b5bde16ba7510b25e73f841bc168a52dec6cf79,$small/8bit/gg/mazy2_bin.zip
pce/Sample 1.pce|42de4bb5acab63b8fc6d8aedc0d1c833a0ea0c75a88cffdeea8a2f26e64c1b8b,$raw/yhzmr442/P.C.Engine/HEAD/sample.pce
pce/Sample 2.pce|427424814c3afa4aa96b988870f88427240c578acf439da710a2d031f50f69dc,$raw/yhzmr442/P.C.Engine/HEAD/sample2.pce
pce/Sample 3.pce|d131c788b67288aa5f3ae15980e69bb91f91a320a49230284fe46b5f055ea72d,$raw/yhzmr442/P.C.Engine/HEAD/sample3.pce
ngp/Air Hockey.ngp|290e64fc72c29e7380294dded7284e10ebc2906a183730e57a30e9fd345c0c0b,$raw/underscore42/airhockey/HEAD/release/airhockey.ngp
ngp/Cracky.zip|7f4a068a4c0f09d0778e7b4210942c469f41b60019634a67c7e0c5b0f557e419,$small/32bit/ngp/cracky_ngp.zip
ngp/Mazy 2.zip|64cdc25f69e1bfbfafc9ab9cfd73632a711a9c0b36c399a06a73fd22056172b6,$small/32bit/ngp/mazy2_ngp.zip
ws/Cracky.zip|2e6c0be9fe90b1c9533c72b8663cf689124222b0aee4e49e84e192fdc2c18681,$small/16bit/ws/cracky_bin.zip
ws/Mazy 2.zip|ac14fdd2871f4471efacb81b61ea6e84c61f69c74f042fde2ff220f50c6caf8f,$small/16bit/ws/mazy2_bin.zip
wsc/WonderCell.wsc|6491b959bb73cc7afbe46e95a923bcf6634bcaea3f8d1153dd24fb218b485aa5,$git/joffb/wondercell/releases/download/v0.2/wondercell.wsc
wsc/Cracky Color.zip|e8a4c6cd33009731c5c8d3867d742d4e78db23ba827a895034ef4e2c41c5c7b9,$small/16bit/wsc/cracky_bin.zip
wsc/Mazy 2 Color.zip|c7b217724ce7be80dacd0a8a0706f15a52794cc613e54e52f3ca4bc0780de453,$small/16bit/wsc/mazy2_bin.zip
a2600/2048.bin|7f8d0bf2a348eca45c8d40acd96860edad9b4ea08725467d69b04420da6cdeae,$raw/unwiredben/2048-2600/HEAD/2048.bin
a2600/Berta and Butterflies.bin|3e0efbbf4aba069cbe06d5bf2795c2110914aa40e378743cfcc40321aae3928d,$git/vandalton/BertaAndButterflies/releases/download/v1.00/berta-and-butterflies.v1.00.ntsc.en.bin
a7800/Cracky.zip|17f79d0ecf2d378098eaffc42f9967556ff37e90d5654f888b07c97f2dd7296f,$small/8bit/atari7800/cracky_bin.zip
a7800/Mazy 2.zip|f789acbce6f902fda9d240fad257ce254f4b189c81f61e8567bb78c5c29f53e2,$small/8bit/atari7800/mazy2_bin.zip
lynx/Cracky.o|f5e4a623d3ce8cb1310a93cbb27f833c8700dbde21627b328e6eddb79a5b69e6,$small/8bit/lynx/cracky_o.zip,cracky.o
lynx/Mazy 2.o|cb5d5196cdd0f72911c1b5c21779c4271d76e260bdbc405b0ebc1014685d8686,$small/8bit/lynx/mazy2_o.zip,mazy2.o
lynx/TreeJumper.lnx|dded012c69f5536b0b3046d23e378465c7d06aa18718a3cdc9e0f7220d4da77a,$raw/OldAtAtari/TreeJumper/a5134a5e0a3bbf8ccf9e6ab7b12390bbfa1cb299/cart/treeJumper.lnx
jaguar/Downfall.zip|ac1b5ebae1e7c703899c62f26397885fcf47d2649c3065ef29b3a80cf3a36e4c,https://reboot-games.com/downloads/Downfall/Downfall_rom.zip
jaguar/2048.jag|311e7a3480041c9ac01a2e129d8aaf5e76d9d5c8879c35fcc1f067582bef0bfe,$raw/toarnold/jag2048/00a703c94fb06876bccf95f85fd4f25970278520/jag2048.jag
jaguar/Jag Ball.j64|0925f029cbffc0c14c868cbf605cfc37c6affa84c5db754143ee0defa384aa3c,$raw/42Bastian/JaguarDemos/1954a05fafd1489bcd3273012df6ca8fc731785d/jag_ball/jag_ball.j64
coleco/Cracky.col|24bfe265964f13508246b3485ba6377377f00439e8582c75bca2123e440cbc22,$small/8bit/coleco/cracky_rom.zip,cracky.rom
coleco/Mazy 2.col|9800b972c6cc352bc66a1e88c8242790087612354cc57b74ec242b05ae7a5260,$small/8bit/coleco/mazy2_rom.zip,mazy2.rom
coleco/Ur.col|48ab32dea01add9e47179914be3dbc7b039fc77a150a2796a5f152ce6f2c86c5,$git/slaapliedje/ur/releases/download/v0.1.7/ur-coleco-v0.1.7.rom
bios/colecovision.rom|0124841d4b50e7b2262dd2c077a79dfbf77dd1212ae3b49a587bffa1d83d9df4,$git/cogliano/ColecoJam_BIOS/releases/download/4/colecojam.bin
vectrex/E-SRG.vec|46aa25e45b7c2b69c504f23decc5034218d8c036214d0e8f99eff4684af20da8,$git/emmulator/vectrex-e-srg/releases/download/v1.1.1/e-srg-1.1.1e.bin
vectrex/Croc and Doc.vec|aa77702b0610f191d04429b05b6c8586ff96c08a56a1877c55481a877fb7da0e,$git/albrechu/CrocNDoc/releases/download/release-1.2/crocndoc.zip,crocndoc.bin
vectrex/Release.vec|e2ad8df414b5fec5296abfc5e05807cdf7489983852852fd2992828566d637df,$raw/malbanGit/VRelease/acd4669714a43181021b5b5a0778b9491f4724fc/release_np.bin
vb/VUEngine Platformer Demo.zip|5682e2390f8805c9968244ca974323aae84f7bb7a6fcd0479232d67466a55cc4,$git/VUEngine/VUEngine-Platformer-Demo/releases/download/v20180905/vuengine-platformer-demo-release-2018-09-05.zip
vb/SPONG.zip|bcce59ef7a8c766ae71cddb134a4b5ddd8478214864d84a67f0b436ea27be874,$git/VUEngine/SPONG/releases/download/v1.0/spong-demo-2019-06-20.zip
vb/Virtual Breakout.vb|e00cde58e710a60d75dbc7ee844f6fe35c074ade0c96941dd2e8298f1ddea09f,$raw/czarh85/virtual-breakout/da8634cbc79d71e99d4bd48d59cf4d8a3866ec88/download/virtual-breakout.vb
pokemini/Controller Test.min|35d5098667f8ce4aa05b34162c585461cd2aecc0d0508b80220654f67d51c408,$git/gus33000/pokemon-mini-controller-test/releases/download/v1.0.0/controllertest.min
pokemini/Mini Cookie.min|a26c317f07029a32996c49f1a85222c710cf6fa74ab9b5695f347ad81262bcb1,http://sebastianmihai.com/downloads/minicookie/minicookie.min
dos/SkyRoads.zip|24762fe14196a642224288fe2063c9d0c0033be9c5b4b2f97fded09390803ee4,http://www.bluemoon.ee/history/skyroads/skyroads.zip
dos/Jetpack.zip|03f4979149bdeeb43091517e0f33f92b14cc2e5d7531e0c524749c3383fc9d4c,https://www.adeptsoftware.com/jetpack/jetpak15.zip
dos/Kazugrid.zip|0806db3a549b5fa696ce19d75c09ce8e68e37b174e22666e18a23286de936991,https://mateusz.fr/kazugrid/kazugrid-1.0.zip
"
fetched=$(mktemp -d); trap 'rm -rf -- "$fetched"' EXIT
get() {   # SHA-256, address
    curl -fsSL --retry 2 --max-time 300 -o "$fetched/$1.part" "$2" || { echo "not there any more: $2"; return 0; }
    if echo "$1 *$fetched/$1.part" | sha256sum -c --quiet > /dev/null 2>&1; then mv "$fetched/$1.part" "$fetched/$1"; else echo "another file than the one that was tested: $2"; fi
}
while IFS=, read -r sum address; do
    while (($(jobs -rp | wc -l) >= 6)); do sleep 0.1; done
    get "$sum" "$address" &
done < <(cut -d'|' -f2 <<< "$games" | cut -d, -f1,2 | sed '/^$/d' | sort -u)
wait
n=0 all=0
while IFS='|' read -r place what; do
    [[ -n $place ]] || continue
    IFS=, read -r sum _ inside <<< "$what"
    all=$((all + 1))
    [[ -s $fetched/$sum ]] || continue
    mkdir -p "$to/${place%/*}"
    if [[ -n $inside ]]; then "$tar" -xOf "$(cygpath -w "$fetched/$sum")" "$inside" > "$to/$place"; else cp "$fetched/$sum" "$to/$place"; fi
    n=$((n + 1))
done <<< "$games"
echo "$n of $all are in $to"
((n == all))
