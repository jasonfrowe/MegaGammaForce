cmake_minimum_required(VERSION 3.21)

include(${CMAKE_CURRENT_LIST_DIR}/tools/rp6502.cmake)

project(MegaGammaForce C CXX ASM)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(ART_PYTHON ${Python3_EXECUTABLE})

add_executable(MegaGammaForce)
rp6502_align(MegaGammaForce "(?!(?:XRAM_IMG_.*|XRAM_SFX_DATA|XRAM_PCM|XRAM_PSG|XRAM_KEYBOARD|XRAM_GAMEPAD|XRAM_HUD|XRAM_BANK.*)$)(?:XRAM_.*)")

# Sprite and tile sheets: images/<name>.png -> <build>/<name>.bin
function(mgf_sheet name w h)
    set(out ${CMAKE_CURRENT_BINARY_DIR}/${name}.bin)
    add_custom_command(
        OUTPUT ${out}
        COMMAND ${ART_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/tools/png2bin.py
            ${CMAKE_CURRENT_SOURCE_DIR}/images/${name}.png ${out} ${w} ${h}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/png2bin.py ${CMAKE_CURRENT_SOURCE_DIR}/images/${name}.png
        VERBATIM
    )
    string(TOUPPER ${name} up)
    rp6502_asset(MegaGammaForce XRAM(XRAM_IMG_${up}) ${out})
endfunction()

mgf_sheet(player 24 24)
mgf_sheet(flame 8 8)
mgf_sheet(vulcan 8 16)
mgf_sheet(shot8 8 8)
mgf_sheet(sword 48 32)
mgf_sheet(beam 32 64)
mgf_sheet(missile 8 8)
mgf_sheet(lock 16 16)
mgf_sheet(enemy16 16 16)
mgf_sheet(enemy32 32 32)
mgf_sheet(bullet8 8 8)
mgf_sheet(bullet16 16 16)
mgf_sheet(expl16 16 16)
mgf_sheet(expl32 32 32)
mgf_sheet(miniship 16 16)
mgf_sheet(gem 8 8)
mgf_sheet(icons 16 16)
mgf_sheet(digits 8 16)
mgf_sheet(banner 64 16)
mgf_sheet(bannernum 16 16)
mgf_sheet(warn_a 64 16)
mgf_sheet(warn_b 24 16)

rp6502_asset(MegaGammaForce XRAM(XRAM_PALETTES) images/palettes.bin)
rp6502_asset(MegaGammaForce XRAM(XRAM_SFX_DATA) music/sfx.bin)

# The sampled sound effects, in the order of src/gen/sfx_ids.h.
set(pcm)
foreach(name hyper player_die big_explode boss_die)
    list(APPEND pcm ${CMAKE_CURRENT_SOURCE_DIR}/music/pcm/${name}.wav)
endforeach()
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/pcm.bin
    COMMAND ${ART_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/tools/mkpcm.py ${CMAKE_CURRENT_BINARY_DIR}/pcm.bin ${pcm}
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/mkpcm.py ${pcm}
    VERBATIM
)
rp6502_asset(MegaGammaForce pcm.bin ${CMAKE_CURRENT_BINARY_DIR}/pcm.bin)

# Each stage's own art, packed as ROM:stage<N>.bin (script, ground, sky),
# loaded into XRAM_BANK when the stage starts, and ROM:boss<N>.bin (the
# boss), loaded into XRAM_BOSS.
function(mgf_bank n kind)
    set(out ${CMAKE_CURRENT_BINARY_DIR}/${kind}${n}.bin)
    file(GLOB deps CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/images/stage${n}/*)
    add_custom_command(
        OUTPUT ${out}
        COMMAND ${ART_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/tools/mkbank.py
            ${CMAKE_CURRENT_SOURCE_DIR}/images/stage${n}/${kind}.json ${out}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/mkbank.py ${CMAKE_CURRENT_SOURCE_DIR}/tools/png2bin.py ${deps}
        VERBATIM
    )
    rp6502_asset(MegaGammaForce ${kind}${n}.bin ${out})
endfunction()

foreach(n RANGE 1 9)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/images/stage${n}/stage.json)
        mgf_bank(${n} stage)
        mgf_bank(${n} boss)
    endif()
endforeach()

# The story's scenes (story/script.txt), the high scores' picture, and the
# jukebox's with its tracks (story/jukebox.txt): see src/screen.h.
file(GLOB story_deps CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/images/story/* ${CMAKE_CURRENT_SOURCE_DIR}/story/*.txt)
function(mgf_screen file)
    set(out ${CMAKE_CURRENT_BINARY_DIR}/${file}.bin)
    add_custom_command(
        OUTPUT ${out}
        COMMAND ${ART_PYTHON} ${CMAKE_CURRENT_SOURCE_DIR}/tools/mkstory.py ${ARGN} ${out}
        DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/mkstory.py ${CMAKE_CURRENT_SOURCE_DIR}/tools/png2bin.py ${story_deps}
        VERBATIM
    )
    rp6502_asset(MegaGammaForce ${file}.bin ${out})
endfunction()

foreach(n RANGE 0 9)
    math(EXPR scene "${n} + 1")
    mgf_screen(scene${n} scene ${scene})
endforeach()
mgf_screen(hiscores hiscores)
mgf_screen(jukebox jukebox)

# Music, streamed from the ROM while playing.
foreach(track Title Stage1 Boss Stage2 Stage3 Boss3 Stage4 Boss4 Stage5 Boss5 Stage6 Boss6 Stage7 Boss7 Stage8 Boss8 Stage9 Final Victory Gameover
        Prologue Briefing ActBreak Epilogue)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/music/${track}.vgm)
        rp6502_asset(MegaGammaForce ${track}.vgm music/${track}.vgm)
    endif()
endforeach()
rp6502_asset(MegaGammaForce help src/help.txt)

# The bosses' code, and the story's, the high scores' and the jukebox's:
# overlays (src/overlay.ld), cut out of the linked program
# as ROM:code<N>.bin and loaded when needed.
target_link_options(MegaGammaForce PRIVATE -T ${CMAKE_CURRENT_SOURCE_DIR}/src/overlay.ld)
set_property(TARGET MegaGammaForce APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/overlay.ld)
foreach(n 1 2 3 4 5 6 7 8 9 S H J B)
    set(out ${CMAKE_CURRENT_BINARY_DIR}/code${n}.bin)
    add_custom_command(TARGET MegaGammaForce POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary --only-section=.ovl${n} $<TARGET_FILE:MegaGammaForce>.elf ${out}
        BYPRODUCTS ${out}
        VERBATIM
    )
    rp6502_byproduct(MegaGammaForce code${n}.bin ${out})
endforeach()

rp6502_executable(MegaGammaForce DATA default RESET default)
rp6502_web(MegaGammaForce)

target_include_directories(MegaGammaForce PRIVATE src)
target_compile_options(MegaGammaForce PRIVATE -Oz -Wall)

target_sources(MegaGammaForce PRIVATE
    src/main.c
    src/util.c
    src/gen/tables.c
    src/sprites.c
    src/bg.c
    src/hud.c
    src/input.c
    src/score.c
    src/targets.c
    src/bullets.c
    src/shots.c
    src/fx.c
    src/player.c
    src/rockets.c
    src/enemies.c
    src/stage.c
    src/boss.c
    src/boss1.c
    src/boss2.c
    src/boss3.c
    src/boss4.c
    src/boss5.c
    src/boss6.c
    src/boss7.c
    src/boss8.c
    src/boss9.c
    src/opl.c
    src/vgm.c
    src/weather.c
    src/music.c
    src/sfx.c
    src/screen.c
    src/cutscene.c
    src/hiscore.c
    src/jukebox.c
)
