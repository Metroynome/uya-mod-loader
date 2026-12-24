#!/bin/sh
set -eu
out=build/dist/ps2
mkdir -p "$out/CHT" "$out/uya/config" "$out/uya/mods/utils"
cp ps2/modules.txt "$out/uya/config/"
cp build/mapscan/mapscan.irx "$out/uya/mods/utils/"
symbol() {
	ee-nm "$work/mod-loader.elf" | awk -v key="$1" '$3==key {print "0x"$1}'
}
for region in ntscu pal ntscj; do
	work=build/$region-ps2
	mkdir -p "$work/publish"
	make -f Makefile.eeglobal PS2=1 REGION="$region" image
	for name in modmenu mod-loader-settings forge maploader; do
		if [ "$name" = maploader ] && [ "$region" = ntscj ]; then continue; fi
		cp "build/$region/publish/$name.$region.bin" "$out/uya/mods/"
	done
	test "$(($(symbol _loader_end)))" -le "$((0x000e0000))"
	test "$(($(symbol campaignEntry)))" -eq "$((0x000c8030))"
	test "$(($(symbol discEntry)))" -eq "$((0x000c80c8))"
done
image=$out/uya/loader.bin
cc -O2 -Wall -Wextra -o build/pack-loader ps2/pack.c
build/pack-loader build/ntscu-ps2/mod-loader.bin build/pal-ps2/mod-loader.bin build/ntscj-ps2/mod-loader.bin "$image"
test "$(wc -c < "$image")" -le 65536
tag=$(od -An -v -tu1 "$image" | awk '{for(i=1;i<=NF;i++) h=(h*33+$i)%4294967296} END {printf "%.0f", h}')
id=0
for region in ntscu pal ntscj; do
	work=build/$region-ps2
	case "$region" in
		ntscu) disc=SCUS_973.53 ;;
		pal) disc=SCES_524.56 ;;
		ntscj) disc=SCPS_150.84 ;;
	esac
	sp=$(symbol campaignEntry)
	mp=$(symbol multiplayerEntry)
	size=$(($(symbol _loader_end) - 0x000c8000))
	# Raw EE writes begin at 0x200ff800.
	ee-gcc -std=gnu99 -Os -finline-functions -G0 -fno-pic -mno-abicalls -nostdlib -nostartfiles -Wl,-T,ps2/bootstrap.ld \
		-DREGION="$id" -DIMAGE_TAG="$tag" -DIMAGE_SIZE="$(wc -c < "$image")" \
		-DRESIDENT_SIZE="$size" -DSP_ENTRY="$sp" -DMP_ENTRY="$mp" ps2/bootstrap.S ps2/bootstrap.c -o "$work/start.elf"
	ee-objcopy -O binary "$work/start.elf" "$work/start.bin"
	test "$(wc -c < "$work/start.bin")" -le 2048
	cht="$out/CHT/$disc.cht"
	od -An -v -tx4 "$work/start.bin" | awk 'BEGIN {addr=537917440} {for(i=1;i<=NF;i++) {printf "%08X %s\n",addr,toupper($i);addr+=4}}' > "$cht"
	# Do not replace an already installed loader jump on later cheat ticks.
	awk -F, '/^patch=/ {
		sub(/\r$/, "", $5)
		if ($3=="E0050010") print "E00627BD " (seen++ ? "00139E0A" : "0012C90A")
		if ($5=="@CAMPAIGN@") $5="0803FE00"
		if ($5=="@MULTIPLAYER@") $5="0803FE02"
		print $3" "$5
	}' "src/template/footer.$region.pnach" >> "$cht"
	test "$(wc -l < "$cht")" -le 256
	id=$((id+1))
done

# Build DL in isolation so a disc build cannot replace an existing card build.
dl=${DL_DIR:-../dl-mod-loader}
lib=$(cd "${LIBRAC4_DIR:-../librac4}" && pwd)
stage=build/disc-dl
mkdir -p "$stage/modules" "$stage/tools" "$out/dl/config" "$out/dl/mods"
cp -R "$dl/src" "$dl/include" "$dl/Makefile.eeglobal" "$stage/"
cp -R "$dl/modules/modmenu" "$dl/modules/mod-loader-settings" "$stage/modules/"
cp "$dl/tools/sections.awk" "$dl/tools/relocate.c" "$stage/tools/"
for region in ntscu pal ntscj ntsck; do
	mkdir -p "$stage/build/$region/publish"
	for name in modmenu mod-loader-settings; do
		make -C "$stage" -f Makefile.eeglobal LIBRAC4_DIR="$lib" REGION="$region" MODULE="modules/$name" IMAGE="$name" image
		cp "$stage/build/$region/publish/$name.$region.bin" "$out/dl/mods/"
	done
done
printf 'modmenu campaign,local\nmod-loader-settings campaign,local\n' > "$out/dl/config/modules.txt"
make -C "$stage" -f Makefile.eeglobal LIBRAC4_DIR="$lib" REGION=ntscu CARD_BOOT=1 DISC_BOOT=1 WORK=build/disc build/disc/mod-loader.elf
work=$stage/build/disc
test "$(($(symbol _loader_start)))" -eq "$((0x000c8000))"
test "$(($(symbol _loader_end)))" -le "$((0x000e0000))"
ee-objcopy -O binary "$work/mod-loader.elf" "$work/dl.bin"
# Keep the cheat bootstrap and its 64 KiB bundle unchanged.
for region in ntscu pal ntscj; do
	work=build/$region-disc
	make -f Makefile.eeglobal PS2=1 DISC_BOOT=1 REGION="$region" WORK="$work" "$work/mod-loader.elf"
	test "$(($(symbol _loader_end)))" -le "$((0x000e0000))"
	test "$(($(symbol discEntry)))" -eq "$((0x000c80c8))"
	ee-objcopy -O binary "$work/mod-loader.elf" "$work/mod-loader.bin"
done
work=$stage/build/disc
image=$work/loader.bin
cc -O2 -Wall -Wextra -DWORDS=49152 -o build/pack-disc ps2/pack.c
build/pack-disc build/ntscu-disc/mod-loader.bin build/pal-disc/mod-loader.bin build/ntscj-disc/mod-loader.bin "$image"
printf '.section .rodata\n.balign 64\n.globl payload\npayload:\n.incbin "%s"\n' "$image" > "$work/image.S"
printf '.balign 64\n.globl deadlocked\n.globl deadlockedEnd\ndeadlocked:\n.incbin "%s"\ndeadlockedEnd:\n' "$work/dl.bin" >> "$work/image.S"
# Asian DL discs load the first game segment at 0x00100080.
ee-gcc -G0 -Os -I"$PS2SDK/ee/include" -I"$PS2SDK/common/include" \
	-DDISC_ENTRY=0x000c80c8 -DDL_HANDOFF="$(symbol cardBootHandoff)" -DDL_CAMPAIGN="$(symbol cardBootCampaign)" \
	ps2/disc.c "$work/image.S" -Wl,-Ttext,0x01000000 -L"$PS2SDK/ee/lib" -lc -lkernel -s -o "$out/rac-mod-loader.elf"
