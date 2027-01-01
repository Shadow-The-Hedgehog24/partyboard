set(GAME_FILES
    src/game/board/ally.c
    src/game/board/audio.c
    src/game/board/basic_space.c
    src/game/board/battle.c
    src/game/board/block.c
    src/game/board/boo.c
    src/game/board/boo_house.c
    src/game/board/bowser.c
    src/game/board/bowser_mode_board.c
    src/game/board/char_wheel.c
    src/game/board/com.c
    src/game/board/com_path.c
    src/game/board/era_rules.c
    src/game/board/fortune.c
    src/game/board/item.c
    src/game/board/item2.c
    src/game/board/item2bb.c
    src/game/board/item2shop.c
    src/game/board/item2use.c
    src/game/board/item3.c
    src/game/board/item3boo.c
    src/game/board/item3gate.c
    src/game/board/item3shop.c
    src/game/board/item3use.c
    src/game/board/item5.c
    src/game/board/item5com.c
    src/game/board/item5scene.c
    src/game/board/item5use.c
    src/game/board/itemdx.c
    src/game/board/itemdxcom.c
    src/game/board/itemdxduel.c
    src/game/board/itemdxuse.c
    src/game/board/last5.c
    src/game/board/lottery.c
    src/game/board/main.c
    src/game/board/mg_setup.c
    src/game/board/model.c
    src/game/board/mp3board.c
    src/game/board/mpsboard.c
    src/game/board/mushroom.c
    src/game/board/orb.c
    src/game/board/orbmp6.c
    src/game/board/orbmp7.c
    src/game/board/orbuse.c
    src/game/board/pause.c
    src/game/board/player.c
    src/game/board/roll.c
    src/game/board/shop.c
    src/game/board/space.c
    src/game/board/star.c
    src/game/board/start.c
    src/game/board/tutorial.c
    src/game/board/ui.c
    src/game/board/view.c
    src/game/board/warp.c
    src/game/board/window.c
    src/game/ClusterExec.c
    src/game/EnvelopeExec.c
    src/game/ShapeExec.c
    src/game/armem.c
    src/game/audio.c
    src/game/bowser_work.c
    src/game/card.c
    src/game/charhook.c
    src/game/chrman.c
    src/game/data.c
    src/game/decode.c
    src/game/dvd.c
    src/game/esprite.c
    src/game/fault.c
    src/game/flag.c
    src/game/font.c
    src/game/frand.c
    src/game/gamework.c
    src/game/hsfanim.c
    src/game/hsfdraw.c
    src/game/hsfex.c
    src/game/hsfload.c
    src/game/hsfman.c
    src/game/hsfmotion.c
    src/game/init.c
    src/game/main.c
    src/game/malloc.c
    src/game/mapspace.c
    src/game/memory.c
    src/game/messdata.c
    src/game/minigame_seq.c
    src/game/mp1mg.c
    src/game/mp3duel.c
    src/game/mp7deluxe.c
    src/game/objdll.c
    src/game/objmain.c
    src/game/objsub.c
    src/game/objsysobj.c
    src/game/ovllist.c
    src/game/pad.c
    src/game/perf.c
    src/game/printfunc.c
    src/game/process.c
    src/game/saveload.c
    src/game/sprman.c
    src/game/sprput.c
    src/game/window.c
    src/game/wipe.c
    src/libhu/setvf.c
    src/libhu/subvf.c
)

set(PORT_FILES
    src/port/achievements.cpp
    src/port/bowser_bridge.cpp
    src/port/byteswap.cpp
    src/port/config.cpp
    src/port/dolassets.cpp
    src/port/file_select.cpp
    src/port/file_select.hpp
    src/port/imgui.cpp
    src/port/io.cpp
    src/port/iso_validate.cpp
    src/port/mod_overlay.cpp
    src/port/OS.c
    src/port/pc_msm.cpp
    src/port/portmain.cpp
    src/port/ppc_thunks.c
    src/port/ppcrecomp64.c
    src/port/settings.cpp
    src/port/stubs.c
    src/port/version.cpp
    src/port/ui/achievements.cpp
    src/port/ui/achievements.hpp
    src/port/ui/bool_button.cpp
    src/port/ui/bool_button.hpp
    src/port/ui/button.cpp
    src/port/ui/button.hpp
    src/port/ui/compat.cpp
    src/port/ui/component.cpp
    src/port/ui/component.hpp
    src/port/ui/controller_config.cpp
    src/port/ui/controller_config.hpp
    src/port/ui/document.cpp
    src/port/ui/document.hpp
    src/port/ui/event.cpp
    src/port/ui/event.hpp
    src/port/ui/graphics_tuner.cpp
    src/port/ui/graphics_tuner.hpp
    src/port/ui/input.cpp
    src/port/ui/input.hpp
    src/port/ui/menu_bar.cpp
    src/port/ui/menu_bar.hpp
    src/port/ui/modal.cpp
    src/port/ui/modal.hpp
    src/port/ui/nav_types.hpp
    src/port/ui/number_button.cpp
    src/port/ui/number_button.hpp
    src/port/ui/overlay.cpp
    src/port/ui/overlay.hpp
    src/port/ui/pane.cpp
    src/port/ui/pane.hpp
    src/port/ui/prelaunch.cpp
    src/port/ui/prelaunch.hpp
    src/port/ui/preset.cpp
    src/port/ui/preset.hpp
    src/port/ui/select_button.cpp
    src/port/ui/select_button.hpp
    src/port/ui/settings.cpp
    src/port/ui/settings.hpp
    src/port/ui/string_button.cpp
    src/port/ui/string_button.hpp
    src/port/ui/tab_bar.cpp
    src/port/ui/tab_bar.hpp
    src/port/ui/ui.cpp
    src/port/ui/ui.hpp
    src/port/ui/window.cpp
    src/port/ui/window.hpp
)

set(N64LIB_FILES
    src/REL/n64lib/mp1_abi.c
    src/REL/n64lib/mp1compat.c
    src/REL/n64lib/mp2_abi.c
    src/REL/n64lib/mp2compat.c
    src/REL/n64lib/mp3_abi.c
    src/REL/n64lib/n64_abi_common.c
    src/REL/n64lib/n64espr.c
    src/REL/n64lib/n64gfx.c
    src/REL/n64lib/n64gmes.c
    src/REL/n64lib/n64hmf.c
    src/REL/n64lib/n64obj.c
    src/REL/n64lib/n64player.c
    src/REL/n64lib/n64recomp.c
    src/REL/n64lib/n64sys.c
)

set(MP3LIB_FILES
    src/REL/mp3/lib/mp3compat.c
    src/REL/mp3/lib/mp3espr.c
    src/REL/mp3/lib/mp3gfx.c
    src/REL/mp3/lib/mp3gmes.c
    src/REL/mp3/lib/mp3hmf.c
    src/REL/mp3/lib/mp3mgflow.c
    src/REL/mp3/lib/mp3obj.c
    src/REL/mp3/lib/mp3player.c
    src/REL/mp3/lib/mp3sys.c
)

set(MP5LIB_FILES
    src/REL/mp5/lib/actman.c
    src/REL/mp5/lib/colman.c
    src/REL/mp5/lib/gamemes.c
    src/REL/mp5/lib/gamemes_mg.c
    src/REL/mp5/lib/mgdata.c
    src/REL/mp5/lib/mp5_ppc_thunks.c
    src/REL/mp5/lib/mp5char.c
    src/REL/mp5/lib/mp5data.c
    src/REL/mp5/lib/mp5engine.c
    src/REL/mp5/lib/mp5gw.c
    src/REL/mp5/lib/mp5snd.c
    src/REL/mp5/lib/score.c
    src/REL/mp5/lib/seqman.c
    src/REL/mp5/lib/timer.c
)

set(MP6LIB_FILES
    src/REL/mp6/lib/m6_actman.c
    src/REL/mp6/lib/m6_colman.c
    src/REL/mp6/lib/m6_gamemes.c
    src/REL/mp6/lib/m6_mgdata.c
    src/REL/mp6/lib/m6_mggamemes.c
    src/REL/mp6/lib/m6_mgscore.c
    src/REL/mp6/lib/m6_mgtimer.c
    src/REL/mp6/lib/m6_seqman.c
    src/REL/mp6/lib/mp6_ppc_thunks.c
    src/REL/mp6/lib/mp6char.c
    src/REL/mp6/lib/mp6data.c
    src/REL/mp6/lib/mp6engine.c
    src/REL/mp6/lib/mp6gw.c
    src/REL/mp6/lib/mp6mic.c
    src/REL/mp6/lib/mp6particle.c
    src/REL/mp6/lib/mp6snd.c
)

set(MP7LIB_FILES
    src/REL/mp7/lib/actman.c
    src/REL/mp7/lib/colman.c
    src/REL/mp7/lib/dc8.c
    src/REL/mp7/lib/gamemes.c
    src/REL/mp7/lib/mgscore.c
    src/REL/mp7/lib/mgtimer.c
    src/REL/mp7/lib/mp7_ppc_thunks.c
    src/REL/mp7/lib/mp7camera.c
    src/REL/mp7/lib/mp7charmap.c
    src/REL/mp7/lib/mp7cluster.c
    src/REL/mp7/lib/mp7data.c
    src/REL/mp7/lib/mp7dbg.c
    src/REL/mp7/lib/mp7engine.c
    src/REL/mp7/lib/mp7extra.c
    src/REL/mp7/lib/mp7heapchk.c
    src/REL/mp7/lib/mp7motend.c
    src/REL/mp7/lib/mp7motion.c
    src/REL/mp7/lib/mp7particle.c
    src/REL/mp7/lib/mp7quat.c
    src/REL/mp7/lib/seqman.c
)

set(MP10LIB_FILES
    src/REL/mp10/lib/mp10mg.c
    src/REL/mp10/lib/mp10mot.c
    src/REL/mp10/lib/mp10runtime.c
)

macro(partyboard_register_all_rels)
    partyboard_add_rel(E3setupDLL FOLDER src/REL/E3setupDLL SOURCES src/REL/E3setupDLL/main.c src/REL/E3setupDLL/mgselect.c)
    partyboard_add_rel(_minigameDLL FOLDER src/REL/_minigameDLL SOURCES src/REL/_minigameDLL/_minigameDLL.c)
    partyboard_add_rel(bootDll FOLDER src/REL/bootDll SOURCES src/REL/bootDll/language.c src/REL/bootDll/main.c)
    partyboard_add_rel(dcruisedll FOLDER src/REL/dcruisedll SOURCES src/REL/dcruisedll/main.c)
    partyboard_add_rel(instDll FOLDER src/REL/instDll SOURCES src/REL/instDll/font.c src/REL/instDll/main.c)
    partyboard_add_rel(m401Dll FOLDER src/REL/m401Dll SOURCES src/REL/m401Dll/main.c src/REL/m401Dll/main_ex.c)
    partyboard_add_rel(m402Dll FOLDER src/REL/m402Dll SOURCES src/REL/m402Dll/main.c)
    partyboard_add_rel(m403Dll FOLDER src/REL/m403Dll SOURCES src/REL/m403Dll/main.c src/REL/m403Dll/scene.c)
    partyboard_add_rel(m404Dll FOLDER src/REL/m404Dll SOURCES src/REL/m404Dll/main.c)
    partyboard_add_rel(m405Dll FOLDER src/REL/m405Dll SOURCES src/REL/m405Dll/main.c)
    partyboard_add_rel(m406Dll FOLDER src/REL/m406Dll SOURCES src/REL/m406Dll/main.c src/REL/m406Dll/map.c src/REL/m406Dll/player.c)
    partyboard_add_rel(m407dll FOLDER src/REL/m407dll SOURCES src/REL/m407dll/camera.c src/REL/m407dll/effect.c src/REL/m407dll/main.c src/REL/m407dll/map.c src/REL/m407dll/player.c src/REL/m407dll/score.c src/REL/m407dll/whomp.c src/REL/m407dll/whomp_score.c)
    partyboard_add_rel(m408Dll FOLDER src/REL/m408Dll SOURCES src/REL/m408Dll/camera.c src/REL/m408Dll/main.c src/REL/m408Dll/object.c src/REL/m408Dll/stage.c)
    partyboard_add_rel(m409Dll FOLDER src/REL/m409Dll SOURCES src/REL/m409Dll/cursor.c src/REL/m409Dll/main.c src/REL/m409Dll/player.c)
    partyboard_add_rel(m410Dll FOLDER src/REL/m410Dll SOURCES src/REL/m410Dll/game.c src/REL/m410Dll/main.c src/REL/m410Dll/player.c src/REL/m410Dll/stage.c)
    partyboard_add_rel(m411Dll FOLDER src/REL/m411Dll SOURCES src/REL/m411Dll/main.c)
    partyboard_add_rel(m412Dll FOLDER src/REL/m412Dll SOURCES src/REL/m412Dll/main.c)
    partyboard_add_rel(m413Dll FOLDER src/REL/m413Dll SOURCES src/REL/m413Dll/main.c)
    partyboard_add_rel(m414Dll FOLDER src/REL/m414Dll SOURCES src/REL/m414Dll/main.c)
    partyboard_add_rel(m415Dll FOLDER src/REL/m415Dll SOURCES src/REL/m415Dll/main.c src/REL/m415Dll/map.c)
    partyboard_add_rel(m416Dll FOLDER src/REL/m416Dll SOURCES src/REL/m416Dll/main.c src/REL/m416Dll/map.c)
    partyboard_add_rel(m417Dll FOLDER src/REL/m417Dll SOURCES src/REL/m417Dll/main.c src/REL/m417Dll/player.c src/REL/m417Dll/sequence.c src/REL/m417Dll/water.c)
    partyboard_add_rel(m418Dll FOLDER src/REL/m418Dll SOURCES src/REL/m418Dll/main.c src/REL/m418Dll/sequence.c)
    partyboard_add_rel(m419Dll FOLDER src/REL/m419Dll SOURCES src/REL/m419Dll/main.c)
    partyboard_add_rel(m420dll FOLDER src/REL/m420dll SOURCES src/REL/m420dll/camera.c src/REL/m420dll/main.c src/REL/m420dll/map.c src/REL/m420dll/player.c src/REL/m420dll/rand.c)
    partyboard_add_rel(m421Dll FOLDER src/REL/m421Dll SOURCES src/REL/m421Dll/main.c src/REL/m421Dll/map.c src/REL/m421Dll/player.c)
    partyboard_add_rel(m422Dll FOLDER src/REL/m422Dll SOURCES src/REL/m422Dll/main.c)
    partyboard_add_rel(m423Dll FOLDER src/REL/m423Dll SOURCES src/REL/m423Dll/main.c)
    partyboard_add_rel(m424Dll FOLDER src/REL/m424Dll SOURCES src/REL/m424Dll/ball.c src/REL/m424Dll/claw.c src/REL/m424Dll/main.c src/REL/m424Dll/map.c)
    partyboard_add_rel(m425Dll FOLDER src/REL/m425Dll SOURCES src/REL/m425Dll/main.c src/REL/m425Dll/thwomp.c)
    partyboard_add_rel(m426Dll FOLDER src/REL/m426Dll SOURCES src/REL/m426Dll/main.c)
    partyboard_add_rel(m427Dll FOLDER src/REL/m427Dll SOURCES src/REL/m427Dll/main.c src/REL/m427Dll/map.c src/REL/m427Dll/player.c)
    partyboard_add_rel(m428Dll FOLDER src/REL/m428Dll SOURCES src/REL/m428Dll/main.c src/REL/m428Dll/map.c src/REL/m428Dll/player.c)
    partyboard_add_rel(m429Dll FOLDER src/REL/m429Dll SOURCES src/REL/m429Dll/main.c)
    partyboard_add_rel(m430Dll FOLDER src/REL/m430Dll SOURCES src/REL/m430Dll/main.c src/REL/m430Dll/player.c src/REL/m430Dll/water.c)
    partyboard_add_rel(m431Dll FOLDER src/REL/m431Dll SOURCES src/REL/m431Dll/main.c src/REL/m431Dll/object.c)
    partyboard_add_rel(m432Dll FOLDER src/REL/m432Dll SOURCES src/REL/m432Dll/main.c)
    partyboard_add_rel(m433Dll FOLDER src/REL/m433Dll SOURCES src/REL/m433Dll/main.c src/REL/m433Dll/map.c src/REL/m433Dll/player.c)
    partyboard_add_rel(m434Dll FOLDER src/REL/m434Dll SOURCES src/REL/m434Dll/fish.c src/REL/m434Dll/main.c src/REL/m434Dll/map.c src/REL/m434Dll/player.c)
    partyboard_add_rel(m435Dll FOLDER src/REL/m435Dll SOURCES src/REL/m435Dll/main.c src/REL/m435Dll/sequence.c)
    partyboard_add_rel(m436Dll FOLDER src/REL/m436Dll SOURCES src/REL/m436Dll/main.c src/REL/m436Dll/sequence.c)
    partyboard_add_rel(m437Dll FOLDER src/REL/m437Dll SOURCES src/REL/m437Dll/main.c src/REL/m437Dll/sequence.c)
    partyboard_add_rel(m438Dll FOLDER src/REL/m438Dll SOURCES src/REL/m438Dll/fire.c src/REL/m438Dll/main.c src/REL/m438Dll/map.c)
    partyboard_add_rel(m439Dll FOLDER src/REL/m439Dll SOURCES src/REL/m439Dll/main.c)
    partyboard_add_rel(m440Dll FOLDER src/REL/m440Dll SOURCES src/REL/m440Dll/main.c src/REL/m440Dll/object.c)
    partyboard_add_rel(m441Dll FOLDER src/REL/m441Dll SOURCES src/REL/m441Dll/main.c)
    partyboard_add_rel(m442Dll FOLDER src/REL/m442Dll SOURCES src/REL/m442Dll/main.c src/REL/m442Dll/score.c)
    partyboard_add_rel(m443Dll FOLDER src/REL/m443Dll SOURCES src/REL/m443Dll/main.c src/REL/m443Dll/map.c src/REL/m443Dll/player.c)
    partyboard_add_rel(m444dll FOLDER src/REL/m444dll SOURCES src/REL/m444dll/datalist.c src/REL/m444dll/main.c src/REL/m444dll/pinball.c src/REL/m444dll/shadow.c)
    partyboard_add_rel(m445Dll FOLDER src/REL/m445Dll SOURCES src/REL/m445Dll/main.c)
    partyboard_add_rel(m446Dll FOLDER src/REL/m446Dll SOURCES src/REL/m446Dll/camera.c src/REL/m446Dll/card.c src/REL/m446Dll/cursor.c src/REL/m446Dll/deck.c src/REL/m446Dll/main.c src/REL/m446Dll/player.c src/REL/m446Dll/stage.c src/REL/m446Dll/table.c)
    partyboard_add_rel(m447dll FOLDER src/REL/m447dll SOURCES src/REL/m447dll/block.c src/REL/m447dll/camera.c src/REL/m447dll/main.c src/REL/m447dll/player.c src/REL/m447dll/player_col.c src/REL/m447dll/stage.c)
    partyboard_add_rel(m448Dll FOLDER src/REL/m448Dll SOURCES src/REL/m448Dll/main.c)
    partyboard_add_rel(m449Dll FOLDER src/REL/m449Dll SOURCES src/REL/m449Dll/main.c)
    partyboard_add_rel(m450Dll FOLDER src/REL/m450Dll SOURCES src/REL/m450Dll/main.c)
    partyboard_add_rel(m451Dll FOLDER src/REL/m451Dll SOURCES src/REL/m451Dll/m451.c)
    partyboard_add_rel(m453Dll FOLDER src/REL/m453Dll SOURCES src/REL/m453Dll/main.c src/REL/m453Dll/map.c src/REL/m453Dll/score.c)
    partyboard_add_rel(m455Dll FOLDER src/REL/m455Dll SOURCES src/REL/m455Dll/main.c src/REL/m455Dll/stage.c)
    partyboard_add_rel(m456Dll FOLDER src/REL/m456Dll SOURCES src/REL/m456Dll/main.c src/REL/m456Dll/stage.c)
    partyboard_add_rel(m457Dll FOLDER src/REL/m457Dll SOURCES src/REL/m457Dll/main.c)
    partyboard_add_rel(m458Dll FOLDER src/REL/m458Dll SOURCES src/REL/m458Dll/main.c)
    partyboard_add_rel(m459dll FOLDER src/REL/m459dll SOURCES src/REL/m459dll/main.c)
    partyboard_add_rel(m460Dll FOLDER src/REL/m460Dll SOURCES src/REL/m460Dll/main.c src/REL/m460Dll/map.c src/REL/m460Dll/player.c src/REL/m460Dll/score.c)
    partyboard_add_rel(m461Dll FOLDER src/REL/m461Dll SOURCES src/REL/m461Dll/main.c)
    partyboard_add_rel(m462Dll FOLDER src/REL/m462Dll SOURCES src/REL/m462Dll/main.c)
    partyboard_add_rel(m463Dll FOLDER src/REL/m463Dll SOURCES src/REL/m463Dll/main.c)
    partyboard_add_rel(mentDll FOLDER src/REL/mentDll SOURCES src/REL/mentDll/ment_recomp.c src/REL/mentDll/ment_rt.c)
    partyboard_add_rel(messDll FOLDER src/REL/messDll SOURCES src/REL/messDll/main.c)
    partyboard_add_rel(mgmodedll FOLDER src/REL/mgmodedll SOURCES src/REL/mgmodedll/battle.c src/REL/mgmodedll/datalist.c src/REL/mgmodedll/free_play.c src/REL/mgmodedll/main.c src/REL/mgmodedll/mgmode.c src/REL/mgmodedll/minigame.c src/REL/mgmodedll/record.c src/REL/mgmodedll/tictactoe.c)
    partyboard_add_rel(modeltestDll FOLDER src/REL/modeltestDll SOURCES src/REL/modeltestDll/main.c src/REL/modeltestDll/modeltest00.c src/REL/modeltestDll/modeltest01.c)
    partyboard_add_rel(modeseldll FOLDER src/REL/modeseldll SOURCES src/REL/modeseldll/datalist.c src/REL/modeseldll/filesel.c src/REL/modeseldll/main.c src/REL/modeseldll/modesel.c)
    partyboard_add_rel(mpexDll FOLDER src/REL/mpexDll SOURCES src/REL/mpexDll/charsel.c src/REL/mpexDll/main.c src/REL/mpexDll/mgname.c src/REL/mpexDll/mpex.c)
    partyboard_add_rel(mstory2Dll FOLDER src/REL/mstory2Dll SOURCES src/REL/mstory2Dll/board_clear.c src/REL/mstory2Dll/board_entrance.c src/REL/mstory2Dll/board_miss.c src/REL/mstory2Dll/ending.c src/REL/mstory2Dll/main.c src/REL/mstory2Dll/mg_clear.c src/REL/mstory2Dll/mg_miss.c src/REL/mstory2Dll/save.c)
    partyboard_add_rel(mstory3Dll FOLDER src/REL/mstory3Dll SOURCES src/REL/mstory3Dll/mstory3_recomp.c src/REL/mstory3Dll/mstory3_rt.c)
    partyboard_add_rel(mstory4Dll FOLDER src/REL/mstory4Dll SOURCES src/REL/mstory4Dll/main.c)
    partyboard_add_rel(mstoryDll FOLDER src/REL/mstoryDll SOURCES src/REL/mstoryDll/board_clear.c src/REL/mstoryDll/board_miss.c src/REL/mstoryDll/main.c src/REL/mstoryDll/mg_clear.c src/REL/mstoryDll/mg_miss.c src/REL/mstoryDll/save.c)
    partyboard_add_rel(option FOLDER src/REL/option SOURCES src/REL/option/camera.c src/REL/option/guide.c src/REL/option/record.c src/REL/option/room.c src/REL/option/rumble.c src/REL/option/scene.c src/REL/option/sound.c src/REL/option/state.c src/REL/option/window.c)
    partyboard_add_rel(present FOLDER src/REL/present SOURCES src/REL/present/camera.c src/REL/present/common.c src/REL/present/init.c src/REL/present/main.c src/REL/present/present.c)
    partyboard_add_rel(resultDll FOLDER src/REL/resultDll SOURCES src/REL/resultDll/result_recomp.c src/REL/resultDll/result_rt.c)
    partyboard_add_rel(selmenuDll FOLDER src/REL/selmenuDll SOURCES src/REL/selmenuDll/main.c)
    partyboard_add_rel(staffDll FOLDER src/REL/staffDll SOURCES src/REL/staffDll/main.c)
    partyboard_add_rel(subchrselDll FOLDER src/REL/subchrselDll SOURCES src/REL/subchrselDll/main.c)
    partyboard_add_rel(w01Dll FOLDER src/REL/w01Dll SOURCES src/REL/board_executor.c src/REL/w01Dll/main.c src/REL/w01Dll/mg_coin.c src/REL/w01Dll/mg_item.c src/REL/w01Dll/mp1boards.c src/REL/w01Dll/mp1dk.c src/REL/w01Dll/mp1eternal.c src/REL/w01Dll/mp1luigi.c src/REL/w01Dll/mp1magma.c src/REL/w01Dll/mp1mario.c src/REL/w01Dll/mp1peach.c src/REL/w01Dll/mp1wario.c src/REL/w01Dll/mp1yoshi.c src/REL/w01Dll/mp2bl.c src/REL/w01Dll/mp2boards.c src/REL/w01Dll/mp2bowser.c src/REL/w01Dll/mp2chance.c src/REL/w01Dll/mp2common.c src/REL/w01Dll/mp2hl.c src/REL/w01Dll/mp2ml.c src/REL/w01Dll/mp2pl.c src/REL/w01Dll/mp2sl.c src/REL/w01Dll/mp2wl.c src/REL/w01Dll/mp3boards.c src/REL/w01Dll/mp3cc.c src/REL/w01Dll/mp3cw.c src/REL/w01Dll/mp3dbs.c src/REL/w01Dll/mp3sd.c src/REL/w01Dll/mp3tut.c src/REL/w01Dll/mp3wi.c src/REL/w01Dll/mp3ww.c src/REL/w01Dll/mp5b_capmachine.c src/REL/w01Dll/mp5b_capmain.c src/REL/w01Dll/mp5b_capsule.c src/REL/w01Dll/mp5b_coin.c src/REL/w01Dll/mp5b_effect.c src/REL/w01Dll/mp5b_mgcircuit.c src/REL/w01Dll/mp5b_roulette.c src/REL/w01Dll/mp5b_sai.c src/REL/w01Dll/mp5boards.c src/REL/w01Dll/mp5bowser.c src/REL/w01Dll/mp5eng_bowser.c src/REL/w01Dll/mp5eng_core.c src/REL/w01Dll/mp5eng_future.c src/REL/w01Dll/mp5eng_pirate.c src/REL/w01Dll/mp5eng_rainbow.c src/REL/w01Dll/mp5eng_sweet.c src/REL/w01Dll/mp5eng_undersea.c src/REL/w01Dll/mp5engine.c src/REL/w01Dll/mp5future.c src/REL/w01Dll/mp5pirate.c src/REL/w01Dll/mp5rainbow.c src/REL/w01Dll/mp5sweet.c src/REL/w01Dll/mp5toy.c src/REL/w01Dll/mp5undersea.c)
    partyboard_add_rel(w01mpsdll FOLDER src/REL/w01mpsdll SOURCES src/REL/w01mpsdll/w01mps_recomp.c src/REL/w01mpsdll/w01mps_rt.c)
    partyboard_add_rel(w01smjdll FOLDER src/REL/w01smjdll SOURCES src/REL/w01smjdll/w01smj_recomp.c src/REL/w01smjdll/w01smj_rt.c)
    partyboard_add_rel(w01smpdll FOLDER src/REL/w01smpdll SOURCES src/REL/w01smpdll/w01smp_recomp.c src/REL/w01smpdll/w01smp_rt.c)
    partyboard_add_rel(w02Dll FOLDER src/REL/w02Dll SOURCES src/REL/board_executor.c src/REL/w02Dll/gamble.c src/REL/w02Dll/gendice.c src/REL/w02Dll/main.c src/REL/w02Dll/mg_coin.c src/REL/w02Dll/mg_item.c src/REL/w02Dll/roulette.c src/REL/w02Dll/shuffleboard.c)
    partyboard_add_rel(w03Dll FOLDER src/REL/w03Dll SOURCES src/REL/board_executor.c src/REL/w03Dll/condor.c src/REL/w03Dll/main.c src/REL/w03Dll/mg_coin.c src/REL/w03Dll/mg_item.c src/REL/w03Dll/river.c src/REL/w03Dll/smoke.c src/REL/w03Dll/statue.c)
    partyboard_add_rel(w04Dll FOLDER src/REL/w04Dll SOURCES src/REL/board_executor.c src/REL/w04Dll/big_boo.c src/REL/w04Dll/boo_event.c src/REL/w04Dll/bridge.c src/REL/w04Dll/main.c src/REL/w04Dll/mg_coin.c src/REL/w04Dll/mg_item.c)
    partyboard_add_rel(w05Dll FOLDER src/REL/w05Dll SOURCES src/REL/board_executor.c src/REL/w05Dll/dolphin.c src/REL/w05Dll/hotel.c src/REL/w05Dll/main.c src/REL/w05Dll/mg_coin.c src/REL/w05Dll/mg_item.c src/REL/w05Dll/monkey.c)
    partyboard_add_rel(w06Dll FOLDER src/REL/w06Dll SOURCES src/REL/board_executor.c src/REL/w06Dll/bowser.c src/REL/w06Dll/bridge.c src/REL/w06Dll/fire.c src/REL/w06Dll/main.c src/REL/w06Dll/mg_coin.c src/REL/w06Dll/mg_item.c)
    partyboard_add_rel(w10Dll FOLDER src/REL/w10Dll SOURCES src/REL/board_executor.c src/REL/w10Dll/host.c src/REL/w10Dll/main.c src/REL/w10Dll/scene.c src/REL/w10Dll/tutorial.c)
    partyboard_add_rel(w20Dll FOLDER src/REL/w20Dll SOURCES src/REL/board_executor.c src/REL/w20Dll/main.c)
    partyboard_add_rel(w21Dll FOLDER src/REL/w21Dll SOURCES src/REL/board_executor.c src/REL/w21Dll/main.c)
    partyboard_add_rel(ztardll FOLDER src/REL/ztardll SOURCES src/REL/ztardll/font.c src/REL/ztardll/main.c src/REL/ztardll/select.c)
    partyboard_add_rel(w01mp1dll FOLDER src/REL/w01Dll SOURCES src/REL/board_executor.c src/REL/w01Dll/parts/w01mp1.c src/REL/w01Dll/mg_coin.c src/REL/w01Dll/mg_item.c src/REL/w01Dll/mp1boards.c src/REL/w01Dll/mp1dk.c src/REL/w01Dll/mp1peach.c src/REL/w01Dll/mp1yoshi.c src/REL/w01Dll/mp1wario.c src/REL/w01Dll/mp1luigi.c src/REL/w01Dll/mp1mario.c src/REL/w01Dll/mp1magma.c src/REL/w01Dll/mp1eternal.c)
    partyboard_add_rel(w01mp2dll FOLDER src/REL/w01Dll SOURCES src/REL/board_executor.c src/REL/w01Dll/parts/w01mp2.c src/REL/w01Dll/mg_coin.c src/REL/w01Dll/mg_item.c src/REL/w01Dll/mp2boards.c src/REL/w01Dll/mp2common.c src/REL/w01Dll/mp2wl.c src/REL/w01Dll/mp2pl.c src/REL/w01Dll/mp2hl.c src/REL/w01Dll/mp2sl.c src/REL/w01Dll/mp2ml.c src/REL/w01Dll/mp2bl.c src/REL/w01Dll/mp2bowser.c src/REL/w01Dll/mp2chance.c)
    partyboard_add_rel(w01mp3dll FOLDER src/REL/w01Dll SOURCES src/REL/board_executor.c src/REL/w01Dll/parts/w01mp3.c src/REL/w01Dll/mg_coin.c src/REL/w01Dll/mg_item.c src/REL/w01Dll/mp3cw.c src/REL/w01Dll/mp3boards.c src/REL/w01Dll/mp3dbs.c src/REL/w01Dll/mp3sd.c src/REL/w01Dll/mp3ww.c src/REL/w01Dll/mp3cc.c src/REL/w01Dll/mp3wi.c src/REL/w01Dll/mp3tut.c)
    partyboard_add_rel(w01mp4dll FOLDER src/REL/w01Dll SOURCES src/REL/board_executor.c src/REL/w01Dll/parts/w01mp4.c src/REL/w01Dll/mg_coin.c src/REL/w01Dll/mg_item.c)
    partyboard_add_rel(w01mp5dll FOLDER src/REL/w01Dll SOURCES src/REL/board_executor.c src/REL/w01Dll/parts/w01mp5.c src/REL/w01Dll/mg_coin.c src/REL/w01Dll/mg_item.c src/REL/w01Dll/mp5boards.c src/REL/w01Dll/mp5engine.c src/REL/w01Dll/mp5toy.c src/REL/w01Dll/mp5bowser.c src/REL/w01Dll/mp5eng_bowser.c src/REL/w01Dll/mp5eng_core.c src/REL/w01Dll/mp5pirate.c src/REL/w01Dll/mp5eng_pirate.c src/REL/w01Dll/mp5b_capmain.c src/REL/w01Dll/mp5b_capsule.c src/REL/w01Dll/mp5b_sai.c src/REL/w01Dll/mp5b_capmachine.c src/REL/w01Dll/mp5b_coin.c src/REL/w01Dll/mp5b_effect.c src/REL/w01Dll/mp5b_roulette.c src/REL/w01Dll/mp5b_mgcircuit.c src/REL/w01Dll/mp5future.c src/REL/w01Dll/mp5eng_future.c src/REL/w01Dll/mp5sweet.c src/REL/w01Dll/mp5eng_sweet.c src/REL/w01Dll/mp5rainbow.c src/REL/w01Dll/mp5eng_rainbow.c src/REL/w01Dll/mp5undersea.c src/REL/w01Dll/mp5eng_undersea.c)
    partyboard_add_rel(w01mp6dll FOLDER src/REL/w01Dll SOURCES src/REL/board_executor.c src/REL/w01Dll/parts/w01mp6.c src/REL/w01Dll/mg_coin.c src/REL/w01Dll/mg_item.c)
    partyboard_add_rel(w01mp7dll FOLDER src/REL/w01Dll SOURCES src/REL/board_executor.c src/REL/w01Dll/parts/w01mp7.c src/REL/w01Dll/mg_coin.c src/REL/w01Dll/mg_item.c)
    partyboard_add_rel(m100dll FOLDER src/REL/mp1/m100Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m100Dll/m100_recomp.c src/REL/mp1/m100Dll/m100_rt.c)
    partyboard_add_rel(m102dll FOLDER src/REL/mp1/m102Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m102Dll/m102_recomp.c src/REL/mp1/m102Dll/m102_rt.c)
    partyboard_add_rel(m103dll FOLDER src/REL/mp1/m103Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m103Dll/m103_recomp.c src/REL/mp1/m103Dll/m103_rt.c)
    partyboard_add_rel(m104dll FOLDER src/REL/mp1/m104Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m104Dll/m104_recomp.c src/REL/mp1/m104Dll/m104_rt.c)
    partyboard_add_rel(m105dll FOLDER src/REL/mp1/m105Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m105Dll/m105_recomp.c src/REL/mp1/m105Dll/m105_rt.c)
    partyboard_add_rel(m107dll FOLDER src/REL/mp1/m107Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m107Dll/m107_recomp.c src/REL/mp1/m107Dll/m107_rt.c)
    partyboard_add_rel(m109dll FOLDER src/REL/mp1/m109Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m109Dll/m109_recomp.c src/REL/mp1/m109Dll/m109_rt.c)
    partyboard_add_rel(m110dll FOLDER src/REL/mp1/m110Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m110Dll/m110_recomp.c src/REL/mp1/m110Dll/m110_rt.c)
    partyboard_add_rel(m111dll FOLDER src/REL/mp1/m111Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m111Dll/m111_recomp.c src/REL/mp1/m111Dll/m111_rt.c)
    partyboard_add_rel(m112dll FOLDER src/REL/mp1/m112Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m112Dll/m112_recomp.c src/REL/mp1/m112Dll/m112_rt.c)
    partyboard_add_rel(m113dll FOLDER src/REL/mp1/m113Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m113Dll/m113_recomp.c src/REL/mp1/m113Dll/m113_rt.c)
    partyboard_add_rel(m114dll FOLDER src/REL/mp1/m114Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m114Dll/m114_recomp.c src/REL/mp1/m114Dll/m114_rt.c)
    partyboard_add_rel(m115dll FOLDER src/REL/mp1/m115Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m115Dll/m115_recomp.c src/REL/mp1/m115Dll/m115_rt.c)
    partyboard_add_rel(m116dll FOLDER src/REL/mp1/m116Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m116Dll/m116_recomp.c src/REL/mp1/m116Dll/m116_rt.c)
    partyboard_add_rel(m117dll FOLDER src/REL/mp1/m117Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m117Dll/m117_recomp.c src/REL/mp1/m117Dll/m117_rt.c)
    partyboard_add_rel(m118dll FOLDER src/REL/mp1/m118Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m118Dll/m118_recomp.c src/REL/mp1/m118Dll/m118_rt.c)
    partyboard_add_rel(m119dll FOLDER src/REL/mp1/m119Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m119Dll/main.c)
    partyboard_add_rel(m120dll FOLDER src/REL/mp1/m120Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m120Dll/m120_recomp.c src/REL/mp1/m120Dll/m120_rt.c)
    partyboard_add_rel(m121dll FOLDER src/REL/mp1/m121Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m121Dll/m121_recomp.c src/REL/mp1/m121Dll/m121_rt.c)
    partyboard_add_rel(m122dll FOLDER src/REL/mp1/m122Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m122Dll/m122_recomp.c src/REL/mp1/m122Dll/m122_rt.c)
    partyboard_add_rel(m123dll FOLDER src/REL/mp1/m123Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m123Dll/m123_recomp.c src/REL/mp1/m123Dll/m123_rt.c)
    partyboard_add_rel(m124dll FOLDER src/REL/mp1/m124Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m124Dll/m124_recomp.c src/REL/mp1/m124Dll/m124_rt.c)
    partyboard_add_rel(m125dll FOLDER src/REL/mp1/m125Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m125Dll/m125_recomp.c src/REL/mp1/m125Dll/m125_rt.c)
    partyboard_add_rel(m126dll FOLDER src/REL/mp1/m126Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m126Dll/m126_recomp.c src/REL/mp1/m126Dll/m126_rt.c)
    partyboard_add_rel(m127dll FOLDER src/REL/mp1/m127Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m127Dll/m127_recomp.c src/REL/mp1/m127Dll/m127_rt.c)
    partyboard_add_rel(m128dll FOLDER src/REL/mp1/m128Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m128Dll/m128_recomp.c src/REL/mp1/m128Dll/m128_rt.c)
    partyboard_add_rel(m129dll FOLDER src/REL/mp1/m129Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m129Dll/m129_recomp.c src/REL/mp1/m129Dll/m129_rt.c)
    partyboard_add_rel(m130dll FOLDER src/REL/mp1/m130Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m130Dll/m130_recomp.c src/REL/mp1/m130Dll/m130_rt.c)
    partyboard_add_rel(m131dll FOLDER src/REL/mp1/m131Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m131Dll/m131_recomp.c src/REL/mp1/m131Dll/m131_rt.c)
    partyboard_add_rel(m132dll FOLDER src/REL/mp1/m132Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m132Dll/m132_recomp.c src/REL/mp1/m132Dll/m132_rt.c)
    partyboard_add_rel(m133dll FOLDER src/REL/mp1/m133Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m133Dll/m133_recomp.c src/REL/mp1/m133Dll/m133_rt.c)
    partyboard_add_rel(m134dll FOLDER src/REL/mp1/m134Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m134Dll/m134_recomp.c src/REL/mp1/m134Dll/m134_rt.c)
    partyboard_add_rel(m135dll FOLDER src/REL/mp1/m135Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m135Dll/m135_recomp.c src/REL/mp1/m135Dll/m135_rt.c)
    partyboard_add_rel(m136dll FOLDER src/REL/mp1/m136Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m136Dll/m136_recomp.c src/REL/mp1/m136Dll/m136_rt.c)
    partyboard_add_rel(m137dll FOLDER src/REL/mp1/m137Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m137Dll/m137_recomp.c src/REL/mp1/m137Dll/m137_rt.c)
    partyboard_add_rel(m138dll FOLDER src/REL/mp1/m138Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m138Dll/m138_recomp.c src/REL/mp1/m138Dll/m138_rt.c)
    partyboard_add_rel(m139dll FOLDER src/REL/mp1/m139Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m139Dll/m139_recomp.c src/REL/mp1/m139Dll/m139_rt.c)
    partyboard_add_rel(m140dll FOLDER src/REL/mp1/m140Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m140Dll/m140_recomp.c src/REL/mp1/m140Dll/m140_rt.c)
    partyboard_add_rel(m141dll FOLDER src/REL/mp1/m141Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m141Dll/m141_recomp.c src/REL/mp1/m141Dll/m141_rt.c)
    partyboard_add_rel(m142dll FOLDER src/REL/mp1/m142Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m142Dll/m142_recomp.c src/REL/mp1/m142Dll/m142_rt.c)
    partyboard_add_rel(m143dll FOLDER src/REL/mp1/m143Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m143Dll/m143_recomp.c src/REL/mp1/m143Dll/m143_rt.c)
    partyboard_add_rel(m144dll FOLDER src/REL/mp1/m144Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m144Dll/m144_recomp.c src/REL/mp1/m144Dll/m144_rt.c)
    partyboard_add_rel(m145dll FOLDER src/REL/mp1/m145Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m145Dll/m145_recomp.c src/REL/mp1/m145Dll/m145_rt.c)
    partyboard_add_rel(m146dll FOLDER src/REL/mp1/m146Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m146Dll/m146_recomp.c src/REL/mp1/m146Dll/m146_rt.c)
    partyboard_add_rel(m147dll FOLDER src/REL/mp1/m147Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m147Dll/m147_recomp.c src/REL/mp1/m147Dll/m147_rt.c)
    partyboard_add_rel(m148dll FOLDER src/REL/mp1/m148Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m148Dll/m148_recomp.c src/REL/mp1/m148Dll/m148_rt.c)
    partyboard_add_rel(m149dll FOLDER src/REL/mp1/m149Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m149Dll/m149_recomp.c src/REL/mp1/m149Dll/m149_rt.c)
    partyboard_add_rel(m150dll FOLDER src/REL/mp1/m150Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m150Dll/m150_recomp.c src/REL/mp1/m150Dll/m150_rt.c)
    partyboard_add_rel(m151dll FOLDER src/REL/mp1/m151Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m151Dll/m151_recomp.c src/REL/mp1/m151Dll/m151_rt.c)
    partyboard_add_rel(m152dll FOLDER src/REL/mp1/m152Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp1/m152Dll/m152_recomp.c src/REL/mp1/m152Dll/m152_rt.c)
    partyboard_add_rel(m201dll FOLDER src/REL/mp2/m201Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m201Dll/m201_recomp.c src/REL/mp2/m201Dll/m201_rt.c)
    partyboard_add_rel(m202dll FOLDER src/REL/mp2/m202Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m202Dll/m202_recomp.c src/REL/mp2/m202Dll/m202_rt.c)
    partyboard_add_rel(m203dll FOLDER src/REL/mp2/m203Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m203Dll/m203_recomp.c src/REL/mp2/m203Dll/m203_rt.c)
    partyboard_add_rel(m204dll FOLDER src/REL/mp2/m204Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m204Dll/m204_recomp.c src/REL/mp2/m204Dll/m204_rt.c)
    partyboard_add_rel(m205dll FOLDER src/REL/mp2/m205Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m205Dll/m205_recomp.c src/REL/mp2/m205Dll/m205_rt.c)
    partyboard_add_rel(m206dll FOLDER src/REL/mp2/m206Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m206Dll/m206_recomp.c src/REL/mp2/m206Dll/m206_rt.c)
    partyboard_add_rel(m207dll FOLDER src/REL/mp2/m207Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m207Dll/m207_recomp.c src/REL/mp2/m207Dll/m207_rt.c)
    partyboard_add_rel(m208dll FOLDER src/REL/mp2/m208Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m208Dll/m208_recomp.c src/REL/mp2/m208Dll/m208_rt.c)
    partyboard_add_rel(m209dll FOLDER src/REL/mp2/m209Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m209Dll/m209_recomp.c src/REL/mp2/m209Dll/m209_rt.c)
    partyboard_add_rel(m210dll FOLDER src/REL/mp2/m210Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m210Dll/m210_recomp.c src/REL/mp2/m210Dll/m210_rt.c)
    partyboard_add_rel(m211dll FOLDER src/REL/mp2/m211Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m211Dll/m211_recomp.c src/REL/mp2/m211Dll/m211_rt.c)
    partyboard_add_rel(m212dll FOLDER src/REL/mp2/m212Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m212Dll/m212_recomp.c src/REL/mp2/m212Dll/m212_rt.c)
    partyboard_add_rel(m213dll FOLDER src/REL/mp2/m213Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m213Dll/m213_recomp.c src/REL/mp2/m213Dll/m213_rt.c)
    partyboard_add_rel(m214dll FOLDER src/REL/mp2/m214Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m214Dll/m214_recomp.c src/REL/mp2/m214Dll/m214_rt.c)
    partyboard_add_rel(m215dll FOLDER src/REL/mp2/m215Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m215Dll/m215_recomp.c src/REL/mp2/m215Dll/m215_rt.c)
    partyboard_add_rel(m216dll FOLDER src/REL/mp2/m216Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m216Dll/m216_recomp.c src/REL/mp2/m216Dll/m216_rt.c)
    partyboard_add_rel(m217dll FOLDER src/REL/mp2/m217Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m217Dll/m217_recomp.c src/REL/mp2/m217Dll/m217_rt.c)
    partyboard_add_rel(m218dll FOLDER src/REL/mp2/m218Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m218Dll/m218_recomp.c src/REL/mp2/m218Dll/m218_rt.c)
    partyboard_add_rel(m219dll FOLDER src/REL/mp2/m219Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m219Dll/m219_recomp.c src/REL/mp2/m219Dll/m219_rt.c)
    partyboard_add_rel(m220dll FOLDER src/REL/mp2/m220Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m220Dll/m220_recomp.c src/REL/mp2/m220Dll/m220_rt.c)
    partyboard_add_rel(m221dll FOLDER src/REL/mp2/m221Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m221Dll/m221_recomp.c src/REL/mp2/m221Dll/m221_rt.c)
    partyboard_add_rel(m222dll FOLDER src/REL/mp2/m222Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m222Dll/m222_recomp.c src/REL/mp2/m222Dll/m222_rt.c)
    partyboard_add_rel(m223dll FOLDER src/REL/mp2/m223Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m223Dll/m223_recomp.c src/REL/mp2/m223Dll/m223_rt.c)
    partyboard_add_rel(m224dll FOLDER src/REL/mp2/m224Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m224Dll/m224_recomp.c src/REL/mp2/m224Dll/m224_rt.c)
    partyboard_add_rel(m225dll FOLDER src/REL/mp2/m225Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m225Dll/m225_recomp.c src/REL/mp2/m225Dll/m225_rt.c)
    partyboard_add_rel(m226dll FOLDER src/REL/mp2/m226Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m226Dll/m226_recomp.c src/REL/mp2/m226Dll/m226_rt.c)
    partyboard_add_rel(m227dll FOLDER src/REL/mp2/m227Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m227Dll/m227_recomp.c src/REL/mp2/m227Dll/m227_rt.c)
    partyboard_add_rel(m228dll FOLDER src/REL/mp2/m228Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m228Dll/m228_recomp.c src/REL/mp2/m228Dll/m228_rt.c)
    partyboard_add_rel(m229dll FOLDER src/REL/mp2/m229Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m229Dll/m229_recomp.c src/REL/mp2/m229Dll/m229_rt.c)
    partyboard_add_rel(m230dll FOLDER src/REL/mp2/m230Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m230Dll/m230_recomp.c src/REL/mp2/m230Dll/m230_rt.c)
    partyboard_add_rel(m231dll FOLDER src/REL/mp2/m231Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m231Dll/m231_recomp.c src/REL/mp2/m231Dll/m231_rt.c)
    partyboard_add_rel(m232dll FOLDER src/REL/mp2/m232Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m232Dll/m232_recomp.c src/REL/mp2/m232Dll/m232_rt.c)
    partyboard_add_rel(m233dll FOLDER src/REL/mp2/m233Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m233Dll/m233_recomp.c src/REL/mp2/m233Dll/m233_rt.c)
    partyboard_add_rel(m234dll FOLDER src/REL/mp2/m234Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m234Dll/m234_recomp.c src/REL/mp2/m234Dll/m234_rt.c)
    partyboard_add_rel(m235dll FOLDER src/REL/mp2/m235Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m235Dll/m235_recomp.c src/REL/mp2/m235Dll/m235_rt.c)
    partyboard_add_rel(m236dll FOLDER src/REL/mp2/m236Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m236Dll/m236_recomp.c src/REL/mp2/m236Dll/m236_rt.c)
    partyboard_add_rel(m237dll FOLDER src/REL/mp2/m237Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m237Dll/m237_recomp.c src/REL/mp2/m237Dll/m237_rt.c)
    partyboard_add_rel(m238dll FOLDER src/REL/mp2/m238Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m238Dll/m238_recomp.c src/REL/mp2/m238Dll/m238_rt.c)
    partyboard_add_rel(m239dll FOLDER src/REL/mp2/m239Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m239Dll/m239_recomp.c src/REL/mp2/m239Dll/m239_rt.c)
    partyboard_add_rel(m240dll FOLDER src/REL/mp2/m240Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m240Dll/m240_recomp.c src/REL/mp2/m240Dll/m240_rt.c)
    partyboard_add_rel(m241dll FOLDER src/REL/mp2/m241Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m241Dll/main.c)
    partyboard_add_rel(m242dll FOLDER src/REL/mp2/m242Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m242Dll/m242_recomp.c src/REL/mp2/m242Dll/m242_rt.c)
    partyboard_add_rel(m243dll FOLDER src/REL/mp2/m243Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m243Dll/m243_recomp.c src/REL/mp2/m243Dll/m243_rt.c)
    partyboard_add_rel(m244dll FOLDER src/REL/mp2/m244Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m244Dll/m244_recomp.c src/REL/mp2/m244Dll/m244_rt.c)
    partyboard_add_rel(m245dll FOLDER src/REL/mp2/m245Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m245Dll/m245_recomp.c src/REL/mp2/m245Dll/m245_rt.c)
    partyboard_add_rel(m246dll FOLDER src/REL/mp2/m246Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m246Dll/m246_recomp.c src/REL/mp2/m246Dll/m246_rt.c)
    partyboard_add_rel(m247dll FOLDER src/REL/mp2/m247Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m247Dll/m247_recomp.c src/REL/mp2/m247Dll/m247_rt.c)
    partyboard_add_rel(m248dll FOLDER src/REL/mp2/m248Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m248Dll/m248_recomp.c src/REL/mp2/m248Dll/m248_rt.c)
    partyboard_add_rel(m249dll FOLDER src/REL/mp2/m249Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m249Dll/m249_recomp.c src/REL/mp2/m249Dll/m249_rt.c)
    partyboard_add_rel(m250dll FOLDER src/REL/mp2/m250Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m250Dll/m250_recomp.c src/REL/mp2/m250Dll/m250_rt.c)
    partyboard_add_rel(m251dll FOLDER src/REL/mp2/m251Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m251Dll/m251_recomp.c src/REL/mp2/m251Dll/m251_rt.c)
    partyboard_add_rel(m253dll FOLDER src/REL/mp2/m253Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m253Dll/m253_recomp.c src/REL/mp2/m253Dll/m253_rt.c)
    partyboard_add_rel(m254dll FOLDER src/REL/mp2/m254Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m254Dll/m254_recomp.c src/REL/mp2/m254Dll/m254_rt.c)
    partyboard_add_rel(m255dll FOLDER src/REL/mp2/m255Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m255Dll/m255_recomp.c src/REL/mp2/m255Dll/m255_rt.c)
    partyboard_add_rel(m256dll FOLDER src/REL/mp2/m256Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m256Dll/m256_recomp.c src/REL/mp2/m256Dll/m256_rt.c)
    partyboard_add_rel(m257dll FOLDER src/REL/mp2/m257Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m257Dll/m257_recomp.c src/REL/mp2/m257Dll/m257_rt.c)
    partyboard_add_rel(m258dll FOLDER src/REL/mp2/m258Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m258Dll/m258_recomp.c src/REL/mp2/m258Dll/m258_rt.c)
    partyboard_add_rel(m259dll FOLDER src/REL/mp2/m259Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m259Dll/m259_recomp.c src/REL/mp2/m259Dll/m259_rt.c)
    partyboard_add_rel(m260dll FOLDER src/REL/mp2/m260Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m260Dll/m260_recomp.c src/REL/mp2/m260Dll/m260_rt.c)
    partyboard_add_rel(m263dll FOLDER src/REL/mp2/m263Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m263Dll/m263_recomp.c src/REL/mp2/m263Dll/m263_rt.c)
    partyboard_add_rel(m266dll FOLDER src/REL/mp2/m266Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m266Dll/m266_recomp.c src/REL/mp2/m266Dll/m266_rt.c)
    partyboard_add_rel(m268dll FOLDER src/REL/mp2/m268Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m268Dll/m268_recomp.c src/REL/mp2/m268Dll/m268_rt.c)
    partyboard_add_rel(m270dll FOLDER src/REL/mp2/m270Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m270Dll/m270_recomp.c src/REL/mp2/m270Dll/m270_rt.c)
    partyboard_add_rel(m272dll FOLDER src/REL/mp2/m272Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m272Dll/m272_recomp.c src/REL/mp2/m272Dll/m272_rt.c)
    partyboard_add_rel(m274dll FOLDER src/REL/mp2/m274Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp2/m274Dll/m274_recomp.c src/REL/mp2/m274Dll/m274_rt.c)
    partyboard_add_rel(m301dll FOLDER src/REL/mp3/m301Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m301Dll/m301_recomp.c src/REL/mp3/m301Dll/m301_rt.c)
    partyboard_add_rel(m302_n64dll FOLDER src/REL/mp3/m302Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m302Dll/m302_recomp.c src/REL/mp3/m302Dll/m302_rt.c)
    partyboard_add_rel(m303_n64dll FOLDER src/REL/mp3/m303Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m303Dll/m303_recomp.c src/REL/mp3/m303Dll/m303_rt.c)
    partyboard_add_rel(m304dll FOLDER src/REL/mp3/m304Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m304Dll/m304_recomp.c src/REL/mp3/m304Dll/m304_rt.c)
    partyboard_add_rel(m305dll FOLDER src/REL/mp3/m305Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m305Dll/m305_recomp.c src/REL/mp3/m305Dll/m305_rt.c)
    partyboard_add_rel(m306dll FOLDER src/REL/mp3/m306Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m306Dll/m306_recomp.c src/REL/mp3/m306Dll/m306_rt.c)
    partyboard_add_rel(m307dll FOLDER src/REL/mp3/m307Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m307Dll/m307_recomp.c src/REL/mp3/m307Dll/m307_rt.c)
    partyboard_add_rel(m308dll FOLDER src/REL/mp3/m308Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m308Dll/m308_recomp.c src/REL/mp3/m308Dll/m308_rt.c)
    partyboard_add_rel(m309dll FOLDER src/REL/mp3/m309Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m309Dll/m309_recomp.c src/REL/mp3/m309Dll/m309_rt.c)
    partyboard_add_rel(m310dll FOLDER src/REL/mp3/m310Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m310Dll/m310_recomp.c src/REL/mp3/m310Dll/m310_rt.c)
    partyboard_add_rel(m311dll FOLDER src/REL/mp3/m311Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m311Dll/m311_recomp.c src/REL/mp3/m311Dll/m311_rt.c)
    partyboard_add_rel(m312dll FOLDER src/REL/mp3/m312Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m312Dll/m312_recomp.c src/REL/mp3/m312Dll/m312_rt.c)
    partyboard_add_rel(m313dll FOLDER src/REL/mp3/m313Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m313Dll/m313_recomp.c src/REL/mp3/m313Dll/m313_rt.c)
    partyboard_add_rel(m314dll FOLDER src/REL/mp3/m314Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m314Dll/m314_recomp.c src/REL/mp3/m314Dll/m314_rt.c)
    partyboard_add_rel(m315dll FOLDER src/REL/mp3/m315Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m315Dll/m315_recomp.c src/REL/mp3/m315Dll/m315_rt.c)
    partyboard_add_rel(m316dll FOLDER src/REL/mp3/m316Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m316Dll/m316_recomp.c src/REL/mp3/m316Dll/m316_rt.c)
    partyboard_add_rel(m317dll FOLDER src/REL/mp3/m317Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m317Dll/m317_recomp.c src/REL/mp3/m317Dll/m317_rt.c)
    partyboard_add_rel(m318dll FOLDER src/REL/mp3/m318Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m318Dll/m318_recomp.c src/REL/mp3/m318Dll/m318_rt.c)
    partyboard_add_rel(m319dll FOLDER src/REL/mp3/m319Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m319Dll/m319_recomp.c src/REL/mp3/m319Dll/m319_rt.c)
    partyboard_add_rel(m320dll FOLDER src/REL/mp3/m320Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m320Dll/m320_recomp.c src/REL/mp3/m320Dll/m320_rt.c)
    partyboard_add_rel(m321dll FOLDER src/REL/mp3/m321Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m321Dll/m321_recomp.c src/REL/mp3/m321Dll/m321_rt.c)
    partyboard_add_rel(m323dll FOLDER src/REL/mp3/m323Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m323Dll/m323_recomp.c src/REL/mp3/m323Dll/m323_rt.c)
    partyboard_add_rel(m324dll FOLDER src/REL/mp3/m324Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m324Dll/m324_recomp.c src/REL/mp3/m324Dll/m324_rt.c)
    partyboard_add_rel(m325dll FOLDER src/REL/mp3/m325Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m325Dll/m325_recomp.c src/REL/mp3/m325Dll/m325_rt.c)
    partyboard_add_rel(m326dll FOLDER src/REL/mp3/m326Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m326Dll/m326_recomp.c src/REL/mp3/m326Dll/m326_rt.c)
    partyboard_add_rel(m327dll FOLDER src/REL/mp3/m327Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m327Dll/m327_recomp.c src/REL/mp3/m327Dll/m327_rt.c)
    partyboard_add_rel(m328dll FOLDER src/REL/mp3/m328Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m328Dll/m328_recomp.c src/REL/mp3/m328Dll/m328_rt.c)
    partyboard_add_rel(m329dll FOLDER src/REL/mp3/m329Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m329Dll/m329_recomp.c src/REL/mp3/m329Dll/m329_rt.c)
    partyboard_add_rel(m330_n64dll FOLDER src/REL/mp3/m330Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m330Dll/m330_recomp.c src/REL/mp3/m330Dll/m330_rt.c)
    partyboard_add_rel(m331dll FOLDER src/REL/mp3/m331Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m331Dll/m331_recomp.c src/REL/mp3/m331Dll/m331_rt.c)
    partyboard_add_rel(m332dll FOLDER src/REL/mp3/m332Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m332Dll/m332_recomp.c src/REL/mp3/m332Dll/m332_rt.c)
    partyboard_add_rel(m333_n64dll FOLDER src/REL/mp3/m333Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m333Dll/m333_recomp.c src/REL/mp3/m333Dll/m333_rt.c)
    partyboard_add_rel(m334dll FOLDER src/REL/mp3/m334Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m334Dll/m334_recomp.c src/REL/mp3/m334Dll/m334_rt.c)
    partyboard_add_rel(m335dll FOLDER src/REL/mp3/m335Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m335Dll/m335_recomp.c src/REL/mp3/m335Dll/m335_rt.c)
    partyboard_add_rel(m336dll FOLDER src/REL/mp3/m336Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m336Dll/m336_recomp.c src/REL/mp3/m336Dll/m336_rt.c)
    partyboard_add_rel(m337dll FOLDER src/REL/mp3/m337Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m337Dll/m337_recomp.c src/REL/mp3/m337Dll/m337_rt.c)
    partyboard_add_rel(m338dll FOLDER src/REL/mp3/m338Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m338Dll/m338_recomp.c src/REL/mp3/m338Dll/m338_rt.c)
    partyboard_add_rel(m339dll FOLDER src/REL/mp3/m339Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m339Dll/m339_recomp.c src/REL/mp3/m339Dll/m339_rt.c)
    partyboard_add_rel(m340dll FOLDER src/REL/mp3/m340Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m340Dll/m340_recomp.c src/REL/mp3/m340Dll/m340_rt.c)
    partyboard_add_rel(m341dll FOLDER src/REL/mp3/m341Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m341Dll/m341_recomp.c src/REL/mp3/m341Dll/m341_rt.c)
    partyboard_add_rel(m342dll FOLDER src/REL/mp3/m342Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m342Dll/m342_recomp.c src/REL/mp3/m342Dll/m342_rt.c)
    partyboard_add_rel(m343dll FOLDER src/REL/mp3/m343Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m343Dll/m343_recomp.c src/REL/mp3/m343Dll/m343_rt.c)
    partyboard_add_rel(m344dll FOLDER src/REL/mp3/m344Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m344Dll/m344_recomp.c src/REL/mp3/m344Dll/m344_rt.c)
    partyboard_add_rel(m345dll FOLDER src/REL/mp3/m345Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m345Dll/m345_recomp.c src/REL/mp3/m345Dll/m345_rt.c)
    partyboard_add_rel(m346dll FOLDER src/REL/mp3/m346Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m346Dll/m346_recomp.c src/REL/mp3/m346Dll/m346_rt.c)
    partyboard_add_rel(m347dll FOLDER src/REL/mp3/m347Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m347Dll/m347_recomp.c src/REL/mp3/m347Dll/m347_rt.c)
    partyboard_add_rel(m348dll FOLDER src/REL/mp3/m348Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m348Dll/m348_recomp.c src/REL/mp3/m348Dll/m348_rt.c)
    partyboard_add_rel(m350dll FOLDER src/REL/mp3/m350Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m350Dll/m350_recomp.c src/REL/mp3/m350Dll/m350_rt.c)
    partyboard_add_rel(m351dll FOLDER src/REL/mp3/m351Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m351Dll/m351_recomp.c src/REL/mp3/m351Dll/m351_rt.c)
    partyboard_add_rel(m352dll FOLDER src/REL/mp3/m352Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m352Dll/m352_recomp.c src/REL/mp3/m352Dll/m352_rt.c)
    partyboard_add_rel(m353dll FOLDER src/REL/mp3/m353Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m353Dll/m353_recomp.c src/REL/mp3/m353Dll/m353_rt.c)
    partyboard_add_rel(m354dll FOLDER src/REL/mp3/m354Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m354Dll/m354_recomp.c src/REL/mp3/m354Dll/m354_rt.c)
    partyboard_add_rel(m356dll FOLDER src/REL/mp3/m356Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m356Dll/m356_recomp.c src/REL/mp3/m356Dll/m356_rt.c)
    partyboard_add_rel(m358dll FOLDER src/REL/mp3/m358Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m358Dll/m358_recomp.c src/REL/mp3/m358Dll/m358_rt.c)
    partyboard_add_rel(m359dll FOLDER src/REL/mp3/m359Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m359Dll/m359_recomp.c src/REL/mp3/m359Dll/m359_rt.c)
    partyboard_add_rel(m360dll FOLDER src/REL/mp3/m360Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m360Dll/m360_recomp.c src/REL/mp3/m360Dll/m360_rt.c)
    partyboard_add_rel(m361dll FOLDER src/REL/mp3/m361Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m361Dll/m361_recomp.c src/REL/mp3/m361Dll/m361_rt.c)
    partyboard_add_rel(m362dll FOLDER src/REL/mp3/m362Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m362Dll/m362_recomp.c src/REL/mp3/m362Dll/m362_rt.c)
    partyboard_add_rel(m363dll FOLDER src/REL/mp3/m363Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m363Dll/m363_recomp.c src/REL/mp3/m363Dll/m363_rt.c)
    partyboard_add_rel(m364dll FOLDER src/REL/mp3/m364Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m364Dll/m364_recomp.c src/REL/mp3/m364Dll/m364_rt.c)
    partyboard_add_rel(m365dll FOLDER src/REL/mp3/m365Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m365Dll/m365_recomp.c src/REL/mp3/m365Dll/m365_rt.c)
    partyboard_add_rel(m366dll FOLDER src/REL/mp3/m366Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m366Dll/m366_recomp.c src/REL/mp3/m366Dll/m366_rt.c)
    partyboard_add_rel(m367dll FOLDER src/REL/mp3/m367Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m367Dll/m367_recomp.c src/REL/mp3/m367Dll/m367_rt.c)
    partyboard_add_rel(m368dll FOLDER src/REL/mp3/m368Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m368Dll/m368_recomp.c src/REL/mp3/m368Dll/m368_rt.c)
    partyboard_add_rel(m369dll FOLDER src/REL/mp3/m369Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m369Dll/m369_recomp.c src/REL/mp3/m369Dll/m369_rt.c)
    partyboard_add_rel(m370dll FOLDER src/REL/mp3/m370Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m370Dll/m370_recomp.c src/REL/mp3/m370Dll/m370_rt.c)
    partyboard_add_rel(m371dll FOLDER src/REL/mp3/m371Dll ERA_LIB n64lib EXTRA_DEFS N64_HAS_MP12MOT_DIRS EXTRA_INCS src/REL/n64lib SOURCES src/REL/mp3/m371Dll/m371_recomp.c src/REL/mp3/m371Dll/m371_rt.c)
    partyboard_add_rel(mp3dueldll FOLDER src/REL/mp3/duelDll SOURCES src/REL/mp3/duelDll/arrow.c src/REL/mp3/duelDll/back.c src/REL/mp3/duelDll/bell.c src/REL/mp3/duelDll/blow.c src/REL/mp3/duelDll/board.c src/REL/mp3/duelDll/booth.c src/REL/mp3/duelDll/comlook.c src/REL/mp3/duelDll/gameguy.c src/REL/mp3/duelDll/gate.c src/REL/mp3/duelDll/ggboxes.c src/REL/mp3/duelDll/gglucky7.c src/REL/mp3/duelDll/ggroulette.c src/REL/mp3/duelDll/ggsweet.c src/REL/mp3/duelDll/main.c src/REL/mp3/duelDll/mover.c src/REL/mp3/duelDll/pipe.c src/REL/mp3/duelDll/player.c src/REL/mp3/duelDll/rules.c src/REL/mp3/duelDll/ui.c src/REL/mp3/duelDll/view.c)
    partyboard_add_rel(m322dll FOLDER src/REL/mp3/m322Dll ERA_LIB mp3lib EXTRA_INCS src/REL/mp3/lib SOURCES src/REL/mp3/m322Dll/main.c)
    partyboard_add_rel(m349dll FOLDER src/REL/mp3/m349Dll ERA_LIB mp3lib EXTRA_INCS src/REL/mp3/lib SOURCES src/REL/mp3/m349Dll/main.c)
    partyboard_add_rel(m355dll FOLDER src/REL/mp3/m355Dll ERA_LIB mp3lib EXTRA_INCS src/REL/mp3/lib SOURCES src/REL/mp3/m355Dll/main.c src/REL/mp3/m355Dll/system.c)
    partyboard_add_rel(m357dll FOLDER src/REL/mp3/m357Dll ERA_LIB mp3lib EXTRA_INCS src/REL/mp3/lib SOURCES src/REL/mp3/m357Dll/main.c src/REL/mp3/m357Dll/system.c)
    partyboard_add_rel(m501dll FOLDER src/REL/mp5/m501Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m501Dll/m501_recomp.c src/REL/mp5/m501Dll/m501_rt.c)
    partyboard_add_rel(m502dll FOLDER src/REL/mp5/m502Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m502Dll/m502_recomp.c src/REL/mp5/m502Dll/m502_rt.c)
    partyboard_add_rel(m503dll FOLDER src/REL/mp5/m503Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m503Dll/m503_recomp.c src/REL/mp5/m503Dll/m503_rt.c)
    partyboard_add_rel(m504dll FOLDER src/REL/mp5/m504Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m504Dll/m504_recomp.c src/REL/mp5/m504Dll/m504_rt.c)
    partyboard_add_rel(m505dll FOLDER src/REL/mp5/m505Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m505Dll/m505_bowser.c src/REL/mp5/m505Dll/m505_recomp.c src/REL/mp5/m505Dll/m505_rt.c)
    partyboard_add_rel(m506dll FOLDER src/REL/mp5/m506Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m506Dll/m506_recomp.c src/REL/mp5/m506Dll/m506_rt.c)
    partyboard_add_rel(m507dll FOLDER src/REL/mp5/m507Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m507Dll/m507_recomp.c src/REL/mp5/m507Dll/m507_rt.c)
    partyboard_add_rel(m508dll FOLDER src/REL/mp5/m508Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m508Dll/m508_recomp.c src/REL/mp5/m508Dll/m508_rt.c)
    partyboard_add_rel(m509dll FOLDER src/REL/mp5/m509Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m509Dll/m509_bowser.c src/REL/mp5/m509Dll/m509_recomp.c src/REL/mp5/m509Dll/m509_rt.c)
    partyboard_add_rel(m510dll FOLDER src/REL/mp5/m510Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m510Dll/m510_bowser.c src/REL/mp5/m510Dll/m510_recomp.c src/REL/mp5/m510Dll/m510_rt.c)
    partyboard_add_rel(m511dll FOLDER src/REL/mp5/m511Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m511Dll/m511_recomp.c src/REL/mp5/m511Dll/m511_rt.c)
    partyboard_add_rel(m512dll FOLDER src/REL/mp5/m512Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m512Dll/m512_recomp.c src/REL/mp5/m512Dll/m512_rt.c)
    partyboard_add_rel(m513dll FOLDER src/REL/mp5/m513Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m513Dll/m513_recomp.c src/REL/mp5/m513Dll/m513_rt.c)
    partyboard_add_rel(m514dll FOLDER src/REL/mp5/m514Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m514Dll/m514_recomp.c src/REL/mp5/m514Dll/m514_rt.c)
    partyboard_add_rel(m515dll FOLDER src/REL/mp5/m515Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m515Dll/m515_recomp.c src/REL/mp5/m515Dll/m515_rt.c)
    partyboard_add_rel(m516dll FOLDER src/REL/mp5/m516Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m516Dll/m516_recomp.c src/REL/mp5/m516Dll/m516_rt.c)
    partyboard_add_rel(m517dll FOLDER src/REL/mp5/m517Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m517Dll/m517_bowser.c src/REL/mp5/m517Dll/m517_recomp.c src/REL/mp5/m517Dll/m517_rt.c)
    partyboard_add_rel(m518dll FOLDER src/REL/mp5/m518Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m518Dll/m518_bowser.c src/REL/mp5/m518Dll/m518_recomp.c src/REL/mp5/m518Dll/m518_rt.c)
    partyboard_add_rel(m519dll FOLDER src/REL/mp5/m519Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m519Dll/m519_bowser.c src/REL/mp5/m519Dll/m519_recomp.c src/REL/mp5/m519Dll/m519_rt.c)
    partyboard_add_rel(m520dll FOLDER src/REL/mp5/m520Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m520Dll/m520_bowser.c src/REL/mp5/m520Dll/m520_recomp.c src/REL/mp5/m520Dll/m520_rt.c)
    partyboard_add_rel(m521dll FOLDER src/REL/mp5/m521Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m521Dll/m521_recomp.c src/REL/mp5/m521Dll/m521_rt.c)
    partyboard_add_rel(m522dll FOLDER src/REL/mp5/m522Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m522Dll/m522_bowser.c src/REL/mp5/m522Dll/m522_recomp.c src/REL/mp5/m522Dll/m522_rt.c)
    partyboard_add_rel(m523dll FOLDER src/REL/mp5/m523Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m523Dll/m523_bowser.c src/REL/mp5/m523Dll/m523_recomp.c src/REL/mp5/m523Dll/m523_rt.c)
    partyboard_add_rel(m524dll FOLDER src/REL/mp5/m524Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m524Dll/m524_recomp.c src/REL/mp5/m524Dll/m524_rt.c)
    partyboard_add_rel(m525dll FOLDER src/REL/mp5/m525Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m525Dll/m525_bowser.c src/REL/mp5/m525Dll/m525_recomp.c src/REL/mp5/m525Dll/m525_rt.c)
    partyboard_add_rel(m526dll FOLDER src/REL/mp5/m526Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m526Dll/m526_bowser.c src/REL/mp5/m526Dll/m526_recomp.c src/REL/mp5/m526Dll/m526_rt.c)
    partyboard_add_rel(m527dll FOLDER src/REL/mp5/m527Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m527Dll/m527_recomp.c src/REL/mp5/m527Dll/m527_rt.c)
    partyboard_add_rel(m528dll FOLDER src/REL/mp5/m528Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m528Dll/m528_recomp.c src/REL/mp5/m528Dll/m528_rt.c)
    partyboard_add_rel(m529dll FOLDER src/REL/mp5/m529Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m529Dll/m529_recomp.c src/REL/mp5/m529Dll/m529_rt.c)
    partyboard_add_rel(m530dll FOLDER src/REL/mp5/m530Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m530Dll/m530_recomp.c src/REL/mp5/m530Dll/m530_rt.c)
    partyboard_add_rel(m531dll FOLDER src/REL/mp5/m531Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m531Dll/m531_recomp.c src/REL/mp5/m531Dll/m531_rt.c)
    partyboard_add_rel(m532dll FOLDER src/REL/mp5/m532Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m532Dll/m532_recomp.c src/REL/mp5/m532Dll/m532_rt.c)
    partyboard_add_rel(m533dll FOLDER src/REL/mp5/m533Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m533Dll/m533_recomp.c src/REL/mp5/m533Dll/m533_rt.c)
    partyboard_add_rel(m534dll FOLDER src/REL/mp5/m534Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m534Dll/m534_recomp.c src/REL/mp5/m534Dll/m534_rt.c)
    partyboard_add_rel(m535dll FOLDER src/REL/mp5/m535Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m535Dll/m535_recomp.c src/REL/mp5/m535Dll/m535_rt.c)
    partyboard_add_rel(m536dll FOLDER src/REL/mp5/m536Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m536Dll/m536_bowser.c src/REL/mp5/m536Dll/m536_recomp.c src/REL/mp5/m536Dll/m536_rt.c)
    partyboard_add_rel(m537dll FOLDER src/REL/mp5/m537Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m537Dll/m537_recomp.c src/REL/mp5/m537Dll/m537_rt.c)
    partyboard_add_rel(m538dll FOLDER src/REL/mp5/m538Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m538Dll/m538_recomp.c src/REL/mp5/m538Dll/m538_rt.c)
    partyboard_add_rel(m539dll FOLDER src/REL/mp5/m539Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m539Dll/m539_recomp.c src/REL/mp5/m539Dll/m539_rt.c)
    partyboard_add_rel(m540dll FOLDER src/REL/mp5/m540Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m540Dll/m540_recomp.c src/REL/mp5/m540Dll/m540_rt.c)
    partyboard_add_rel(m541dll FOLDER src/REL/mp5/m541Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m541Dll/m541_recomp.c src/REL/mp5/m541Dll/m541_rt.c)
    partyboard_add_rel(m542dll FOLDER src/REL/mp5/m542Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m542Dll/m542_recomp.c src/REL/mp5/m542Dll/m542_rt.c)
    partyboard_add_rel(m543dll FOLDER src/REL/mp5/m543Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m543Dll/m543_recomp.c src/REL/mp5/m543Dll/m543_rt.c)
    partyboard_add_rel(m544dll FOLDER src/REL/mp5/m544Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m544Dll/m544_recomp.c src/REL/mp5/m544Dll/m544_rt.c)
    partyboard_add_rel(m545dll FOLDER src/REL/mp5/m545Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m545Dll/m545_recomp.c src/REL/mp5/m545Dll/m545_rt.c)
    partyboard_add_rel(m546dll FOLDER src/REL/mp5/m546Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m546Dll/m546_recomp.c src/REL/mp5/m546Dll/m546_rt.c)
    partyboard_add_rel(m547dll FOLDER src/REL/mp5/m547Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m547Dll/m547_recomp.c src/REL/mp5/m547Dll/m547_rt.c)
    partyboard_add_rel(m548dll FOLDER src/REL/mp5/m548Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m548Dll/m548_recomp.c src/REL/mp5/m548Dll/m548_rt.c)
    partyboard_add_rel(m549dll FOLDER src/REL/mp5/m549Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m549Dll/m549_recomp.c src/REL/mp5/m549Dll/m549_rt.c)
    partyboard_add_rel(m550dll FOLDER src/REL/mp5/m550Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m550Dll/m550_recomp.c src/REL/mp5/m550Dll/m550_rt.c)
    partyboard_add_rel(m551dll FOLDER src/REL/mp5/m551Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m551Dll/m551_recomp.c src/REL/mp5/m551Dll/m551_rt.c)
    partyboard_add_rel(m552dll FOLDER src/REL/mp5/m552Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m552Dll/m552_recomp.c src/REL/mp5/m552Dll/m552_rt.c)
    partyboard_add_rel(m553dll FOLDER src/REL/mp5/m553Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m553Dll/m553_recomp.c src/REL/mp5/m553Dll/m553_rt.c)
    partyboard_add_rel(m554dll FOLDER src/REL/mp5/m554Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m554Dll/m554_recomp.c src/REL/mp5/m554Dll/m554_rt.c)
    partyboard_add_rel(m555dll FOLDER src/REL/mp5/m555Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m555Dll/m555_recomp.c src/REL/mp5/m555Dll/m555_rt.c)
    partyboard_add_rel(m559dll FOLDER src/REL/mp5/m559Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m559Dll/m559_bowser.c src/REL/mp5/m559Dll/m559_recomp.c src/REL/mp5/m559Dll/m559_rt.c)
    partyboard_add_rel(m560dll FOLDER src/REL/mp5/m560Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m560Dll/m560_bowser.c src/REL/mp5/m560Dll/m560_recomp.c src/REL/mp5/m560Dll/m560_rt.c)
    partyboard_add_rel(m561dll FOLDER src/REL/mp5/m561Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m561Dll/m561_bowser.c src/REL/mp5/m561Dll/m561_recomp.c src/REL/mp5/m561Dll/m561_rt.c)
    partyboard_add_rel(m562dll FOLDER src/REL/mp5/m562Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m562Dll/m562_bowser.c src/REL/mp5/m562Dll/m562_recomp.c src/REL/mp5/m562Dll/m562_rt.c)
    partyboard_add_rel(m563dll FOLDER src/REL/mp5/m563Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m563Dll/m563_recomp.c src/REL/mp5/m563Dll/m563_rt.c)
    partyboard_add_rel(m564dll FOLDER src/REL/mp5/m564Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m564Dll/m564_bowser.c src/REL/mp5/m564Dll/m564_recomp.c src/REL/mp5/m564Dll/m564_rt.c)
    partyboard_add_rel(m565dll FOLDER src/REL/mp5/m565Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m565Dll/m565_bowser.c src/REL/mp5/m565Dll/m565_recomp.c src/REL/mp5/m565Dll/m565_rt.c)
    partyboard_add_rel(m566dll FOLDER src/REL/mp5/m566Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m566Dll/m566_recomp.c src/REL/mp5/m566Dll/m566_rt.c)
    partyboard_add_rel(m567dll FOLDER src/REL/mp5/m567Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m567Dll/m567_recomp.c src/REL/mp5/m567Dll/m567_rt.c)
    partyboard_add_rel(m568dll FOLDER src/REL/mp5/m568Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m568Dll/m568_bowser.c src/REL/mp5/m568Dll/m568_recomp.c src/REL/mp5/m568Dll/m568_rt.c)
    partyboard_add_rel(m569dll FOLDER src/REL/mp5/m569Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m569Dll/m569_recomp.c src/REL/mp5/m569Dll/m569_rt.c)
    partyboard_add_rel(m570dll FOLDER src/REL/mp5/m570Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m570Dll/m570_bowser.c src/REL/mp5/m570Dll/m570_recomp.c src/REL/mp5/m570Dll/m570_rt.c)
    partyboard_add_rel(m571dll FOLDER src/REL/mp5/m571Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m571Dll/m571_recomp.c src/REL/mp5/m571Dll/m571_rt.c)
    partyboard_add_rel(m572dll FOLDER src/REL/mp5/m572Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m572Dll/m572_recomp.c src/REL/mp5/m572Dll/m572_rt.c)
    partyboard_add_rel(m573dll FOLDER src/REL/mp5/m573Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m573Dll/m573_recomp.c src/REL/mp5/m573Dll/m573_rt.c)
    partyboard_add_rel(m574dll FOLDER src/REL/mp5/m574Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m574Dll/m574_recomp.c src/REL/mp5/m574Dll/m574_rt.c)
    partyboard_add_rel(m575dll FOLDER src/REL/mp5/m575Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m575Dll/m575_recomp.c src/REL/mp5/m575Dll/m575_rt.c)
    partyboard_add_rel(m576dll FOLDER src/REL/mp5/m576Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m576Dll/m576_bowser.c src/REL/mp5/m576Dll/m576_recomp.c src/REL/mp5/m576Dll/m576_rt.c)
    partyboard_add_rel(m577dll FOLDER src/REL/mp5/m577Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m577Dll/m577_recomp.c src/REL/mp5/m577Dll/m577_rt.c)
    partyboard_add_rel(m579dll FOLDER src/REL/mp5/m579Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m579Dll/m579_recomp.c src/REL/mp5/m579Dll/m579_rt.c)
    partyboard_add_rel(m580dll FOLDER src/REL/mp5/m580Dll ERA_LIB mp5lib EXTRA_INCS src/REL/mp5/lib SOURCES src/REL/mp5/m580Dll/m580_bowser.c src/REL/mp5/m580Dll/m580_recomp.c src/REL/mp5/m580Dll/m580_rt.c)
    partyboard_add_rel(m601dll FOLDER src/REL/mp6/m601Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m601Dll/m601_recomp.c src/REL/mp6/m601Dll/m601_rt.c)
    partyboard_add_rel(m602dll FOLDER src/REL/mp6/m602Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m602Dll/m602_recomp.c src/REL/mp6/m602Dll/m602_rt.c)
    partyboard_add_rel(m603dll FOLDER src/REL/mp6/m603Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m603Dll/m603_recomp.c src/REL/mp6/m603Dll/m603_rt.c)
    partyboard_add_rel(m604dll FOLDER src/REL/mp6/m604Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m604Dll/m604_recomp.c src/REL/mp6/m604Dll/m604_rt.c)
    partyboard_add_rel(m605dll FOLDER src/REL/mp6/m605Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m605Dll/m605_bowser.c src/REL/mp6/m605Dll/m605_recomp.c src/REL/mp6/m605Dll/m605_rt.c)
    partyboard_add_rel(m606dll FOLDER src/REL/mp6/m606Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m606Dll/m606_recomp.c src/REL/mp6/m606Dll/m606_rt.c)
    partyboard_add_rel(m607dll FOLDER src/REL/mp6/m607Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m607Dll/m607_recomp.c src/REL/mp6/m607Dll/m607_rt.c)
    partyboard_add_rel(m608dll FOLDER src/REL/mp6/m608Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m608Dll/m608_recomp.c src/REL/mp6/m608Dll/m608_rt.c)
    partyboard_add_rel(m609dll FOLDER src/REL/mp6/m609Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m609Dll/m609_bowser.c src/REL/mp6/m609Dll/m609_recomp.c src/REL/mp6/m609Dll/m609_rt.c)
    partyboard_add_rel(m610dll FOLDER src/REL/mp6/m610Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m610Dll/m610_recomp.c src/REL/mp6/m610Dll/m610_rt.c)
    partyboard_add_rel(m611dll FOLDER src/REL/mp6/m611Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m611Dll/m611_recomp.c src/REL/mp6/m611Dll/m611_rt.c)
    partyboard_add_rel(m612dll FOLDER src/REL/mp6/m612Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m612Dll/m612_bowser.c src/REL/mp6/m612Dll/m612_recomp.c src/REL/mp6/m612Dll/m612_rt.c)
    partyboard_add_rel(m613dll FOLDER src/REL/mp6/m613Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m613Dll/m613_recomp.c src/REL/mp6/m613Dll/m613_rt.c)
    partyboard_add_rel(m614dll FOLDER src/REL/mp6/m614Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m614Dll/m614_recomp.c src/REL/mp6/m614Dll/m614_rt.c)
    partyboard_add_rel(m615dll FOLDER src/REL/mp6/m615Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m615Dll/m615_recomp.c src/REL/mp6/m615Dll/m615_rt.c)
    partyboard_add_rel(m616dll FOLDER src/REL/mp6/m616Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m616Dll/m616_recomp.c src/REL/mp6/m616Dll/m616_rt.c)
    partyboard_add_rel(m617dll FOLDER src/REL/mp6/m617Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m617Dll/m617_recomp.c src/REL/mp6/m617Dll/m617_rt.c)
    partyboard_add_rel(m618dll FOLDER src/REL/mp6/m618Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m618Dll/m618_recomp.c src/REL/mp6/m618Dll/m618_rt.c)
    partyboard_add_rel(m619dll FOLDER src/REL/mp6/m619Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m619Dll/m619_bowser.c src/REL/mp6/m619Dll/m619_recomp.c src/REL/mp6/m619Dll/m619_rt.c)
    partyboard_add_rel(m620dll FOLDER src/REL/mp6/m620Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m620Dll/m620_recomp.c src/REL/mp6/m620Dll/m620_rt.c)
    partyboard_add_rel(m621dll FOLDER src/REL/mp6/m621Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m621Dll/m621_recomp.c src/REL/mp6/m621Dll/m621_rt.c)
    partyboard_add_rel(m622dll FOLDER src/REL/mp6/m622Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m622Dll/m622_recomp.c src/REL/mp6/m622Dll/m622_rt.c)
    partyboard_add_rel(m623dll FOLDER src/REL/mp6/m623Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m623Dll/m623_recomp.c src/REL/mp6/m623Dll/m623_rt.c)
    partyboard_add_rel(m624dll FOLDER src/REL/mp6/m624Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m624Dll/m624_recomp.c src/REL/mp6/m624Dll/m624_rt.c)
    partyboard_add_rel(m625dll FOLDER src/REL/mp6/m625Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m625Dll/m625_bowser.c src/REL/mp6/m625Dll/m625_recomp.c src/REL/mp6/m625Dll/m625_rt.c)
    partyboard_add_rel(m626dll FOLDER src/REL/mp6/m626Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m626Dll/m626_bowser.c src/REL/mp6/m626Dll/m626_recomp.c src/REL/mp6/m626Dll/m626_rt.c)
    partyboard_add_rel(m627dll FOLDER src/REL/mp6/m627Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m627Dll/m627_bowser.c src/REL/mp6/m627Dll/m627_recomp.c src/REL/mp6/m627Dll/m627_rt.c)
    partyboard_add_rel(m628dll FOLDER src/REL/mp6/m628Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m628Dll/m628_bowser.c src/REL/mp6/m628Dll/m628_recomp.c src/REL/mp6/m628Dll/m628_rt.c)
    partyboard_add_rel(m629dll FOLDER src/REL/mp6/m629Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m629Dll/m629_recomp.c src/REL/mp6/m629Dll/m629_rt.c)
    partyboard_add_rel(m630dll FOLDER src/REL/mp6/m630Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m630Dll/m630_bowser.c src/REL/mp6/m630Dll/m630_recomp.c src/REL/mp6/m630Dll/m630_rt.c)
    partyboard_add_rel(m631dll FOLDER src/REL/mp6/m631Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m631Dll/m631_bowser.c src/REL/mp6/m631Dll/m631_recomp.c src/REL/mp6/m631Dll/m631_rt.c)
    partyboard_add_rel(m632dll FOLDER src/REL/mp6/m632Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m632Dll/m632_bowser.c src/REL/mp6/m632Dll/m632_recomp.c src/REL/mp6/m632Dll/m632_rt.c)
    partyboard_add_rel(m633dll FOLDER src/REL/mp6/m633Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m633Dll/m633_bowser.c src/REL/mp6/m633Dll/m633_recomp.c src/REL/mp6/m633Dll/m633_rt.c)
    partyboard_add_rel(m634dll FOLDER src/REL/mp6/m634Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m634Dll/m634_recomp.c src/REL/mp6/m634Dll/m634_rt.c)
    partyboard_add_rel(m635dll FOLDER src/REL/mp6/m635Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m635Dll/m635_recomp.c src/REL/mp6/m635Dll/m635_rt.c)
    partyboard_add_rel(m636dll FOLDER src/REL/mp6/m636Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m636Dll/m636_recomp.c src/REL/mp6/m636Dll/m636_rt.c)
    partyboard_add_rel(m637dll FOLDER src/REL/mp6/m637Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m637Dll/m637_recomp.c src/REL/mp6/m637Dll/m637_rt.c)
    partyboard_add_rel(m638dll FOLDER src/REL/mp6/m638Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m638Dll/m638_recomp.c src/REL/mp6/m638Dll/m638_rt.c)
    partyboard_add_rel(m639dll FOLDER src/REL/mp6/m639Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m639Dll/m639_recomp.c src/REL/mp6/m639Dll/m639_rt.c)
    partyboard_add_rel(m640dll FOLDER src/REL/mp6/m640Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m640Dll/m640_recomp.c src/REL/mp6/m640Dll/m640_rt.c)
    partyboard_add_rel(m641dll FOLDER src/REL/mp6/m641Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m641Dll/m641_recomp.c src/REL/mp6/m641Dll/m641_rt.c)
    partyboard_add_rel(m642dll FOLDER src/REL/mp6/m642Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m642Dll/m642_recomp.c src/REL/mp6/m642Dll/m642_rt.c)
    partyboard_add_rel(m643dll FOLDER src/REL/mp6/m643Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m643Dll/m643_recomp.c src/REL/mp6/m643Dll/m643_rt.c)
    partyboard_add_rel(m644dll FOLDER src/REL/mp6/m644Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m644Dll/m644_recomp.c src/REL/mp6/m644Dll/m644_rt.c)
    partyboard_add_rel(m645dll FOLDER src/REL/mp6/m645Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m645Dll/m645_recomp.c src/REL/mp6/m645Dll/m645_rt.c)
    partyboard_add_rel(m646dll FOLDER src/REL/mp6/m646Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m646Dll/m646_recomp.c src/REL/mp6/m646Dll/m646_rt.c)
    partyboard_add_rel(m647dll FOLDER src/REL/mp6/m647Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m647Dll/m647_recomp.c src/REL/mp6/m647Dll/m647_rt.c)
    partyboard_add_rel(m648dll FOLDER src/REL/mp6/m648Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m648Dll/m648_recomp.c src/REL/mp6/m648Dll/m648_rt.c)
    partyboard_add_rel(m649dll FOLDER src/REL/mp6/m649Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m649Dll/m649_recomp.c src/REL/mp6/m649Dll/m649_rt.c)
    partyboard_add_rel(m650dll FOLDER src/REL/mp6/m650Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m650Dll/m650_recomp.c src/REL/mp6/m650Dll/m650_rt.c)
    partyboard_add_rel(m651dll FOLDER src/REL/mp6/m651Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m651Dll/m651_recomp.c src/REL/mp6/m651Dll/m651_rt.c)
    partyboard_add_rel(m652dll FOLDER src/REL/mp6/m652Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m652Dll/m652_recomp.c src/REL/mp6/m652Dll/m652_rt.c)
    partyboard_add_rel(m653dll FOLDER src/REL/mp6/m653Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m653Dll/m653_recomp.c src/REL/mp6/m653Dll/m653_rt.c)
    partyboard_add_rel(m654dll FOLDER src/REL/mp6/m654Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m654Dll/m654_recomp.c src/REL/mp6/m654Dll/m654_rt.c)
    partyboard_add_rel(m655dll FOLDER src/REL/mp6/m655Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m655Dll/m655_recomp.c src/REL/mp6/m655Dll/m655_rt.c)
    partyboard_add_rel(m656dll FOLDER src/REL/mp6/m656Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m656Dll/m656_recomp.c src/REL/mp6/m656Dll/m656_rt.c)
    partyboard_add_rel(m657dll FOLDER src/REL/mp6/m657Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m657Dll/m657_recomp.c src/REL/mp6/m657Dll/m657_rt.c)
    partyboard_add_rel(m658dll FOLDER src/REL/mp6/m658Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m658Dll/m658_recomp.c src/REL/mp6/m658Dll/m658_rt.c)
    partyboard_add_rel(m659dll FOLDER src/REL/mp6/m659Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m659Dll/m659_recomp.c src/REL/mp6/m659Dll/m659_rt.c)
    partyboard_add_rel(m660dll FOLDER src/REL/mp6/m660Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m660Dll/m660_recomp.c src/REL/mp6/m660Dll/m660_rt.c)
    partyboard_add_rel(m661dll FOLDER src/REL/mp6/m661Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m661Dll/m661_recomp.c src/REL/mp6/m661Dll/m661_rt.c)
    partyboard_add_rel(m662dll FOLDER src/REL/mp6/m662Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m662Dll/m662_recomp.c src/REL/mp6/m662Dll/m662_rt.c)
    partyboard_add_rel(m663dll FOLDER src/REL/mp6/m663Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m663Dll/m663_recomp.c src/REL/mp6/m663Dll/m663_rt.c)
    partyboard_add_rel(m664dll FOLDER src/REL/mp6/m664Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m664Dll/m664_bowser.c src/REL/mp6/m664Dll/m664_recomp.c src/REL/mp6/m664Dll/m664_rt.c)
    partyboard_add_rel(m665dll FOLDER src/REL/mp6/m665Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m665Dll/m665_bowser.c src/REL/mp6/m665Dll/m665_recomp.c src/REL/mp6/m665Dll/m665_rt.c)
    partyboard_add_rel(m666dll FOLDER src/REL/mp6/m666Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m666Dll/m666_bowser.c src/REL/mp6/m666Dll/m666_recomp.c src/REL/mp6/m666Dll/m666_rt.c)
    partyboard_add_rel(m667dll FOLDER src/REL/mp6/m667Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m667Dll/m667_recomp.c src/REL/mp6/m667Dll/m667_rt.c)
    partyboard_add_rel(m668dll FOLDER src/REL/mp6/m668Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m668Dll/m668_recomp.c src/REL/mp6/m668Dll/m668_rt.c)
    partyboard_add_rel(m669dll FOLDER src/REL/mp6/m669Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m669Dll/m669_bowser.c src/REL/mp6/m669Dll/m669_recomp.c src/REL/mp6/m669Dll/m669_rt.c)
    partyboard_add_rel(m670dll FOLDER src/REL/mp6/m670Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m670Dll/m670_bowser.c src/REL/mp6/m670Dll/m670_recomp.c src/REL/mp6/m670Dll/m670_rt.c)
    partyboard_add_rel(m671dll FOLDER src/REL/mp6/m671Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m671Dll/m671_bowser.c src/REL/mp6/m671Dll/m671_recomp.c src/REL/mp6/m671Dll/m671_rt.c)
    partyboard_add_rel(m672dll FOLDER src/REL/mp6/m672Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m672Dll/m672_bowser.c src/REL/mp6/m672Dll/m672_recomp.c src/REL/mp6/m672Dll/m672_rt.c)
    partyboard_add_rel(m673dll FOLDER src/REL/mp6/m673Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m673Dll/m673_bowser.c src/REL/mp6/m673Dll/m673_recomp.c src/REL/mp6/m673Dll/m673_rt.c)
    partyboard_add_rel(m674dll FOLDER src/REL/mp6/m674Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m674Dll/m674_recomp.c src/REL/mp6/m674Dll/m674_rt.c)
    partyboard_add_rel(m675dll FOLDER src/REL/mp6/m675Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m675Dll/m675_recomp.c src/REL/mp6/m675Dll/m675_rt.c)
    partyboard_add_rel(m676dll FOLDER src/REL/mp6/m676Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m676Dll/m676_recomp.c src/REL/mp6/m676Dll/m676_rt.c)
    partyboard_add_rel(m677dll FOLDER src/REL/mp6/m677Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m677Dll/m677_recomp.c src/REL/mp6/m677Dll/m677_rt.c)
    partyboard_add_rel(m678dll FOLDER src/REL/mp6/m678Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m678Dll/m678_recomp.c src/REL/mp6/m678Dll/m678_rt.c)
    partyboard_add_rel(m679dll FOLDER src/REL/mp6/m679Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m679Dll/m679_recomp.c src/REL/mp6/m679Dll/m679_rt.c)
    partyboard_add_rel(m680dll FOLDER src/REL/mp6/m680Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m680Dll/m680_recomp.c src/REL/mp6/m680Dll/m680_rt.c)
    partyboard_add_rel(m681dll FOLDER src/REL/mp6/m681Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m681Dll/m681_recomp.c src/REL/mp6/m681Dll/m681_rt.c)
    partyboard_add_rel(m699dll FOLDER src/REL/mp6/m699Dll ERA_LIB mp6lib EXTRA_INCS src/REL/mp6/lib SOURCES src/REL/mp6/m699Dll/m699_recomp.c src/REL/mp6/m699Dll/m699_rt.c)
    partyboard_add_rel(m701dll FOLDER src/REL/mp7/m701Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m701Dll/m701_bowser.c src/REL/mp7/m701Dll/m701_recomp.c src/REL/mp7/m701Dll/m701_rt.c)
    partyboard_add_rel(m702dll FOLDER src/REL/mp7/m702Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m702Dll/m702_bowser.c src/REL/mp7/m702Dll/m702_recomp.c src/REL/mp7/m702Dll/m702_rt.c)
    partyboard_add_rel(m703dll FOLDER src/REL/mp7/m703Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m703Dll/m703_bowser.c src/REL/mp7/m703Dll/m703_recomp.c src/REL/mp7/m703Dll/m703_rt.c)
    partyboard_add_rel(m704dll FOLDER src/REL/mp7/m704Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m704Dll/m704_prize.c src/REL/mp7/m704Dll/m704_recomp.c src/REL/mp7/m704Dll/m704_rt.c)
    partyboard_add_rel(m705dll FOLDER src/REL/mp7/m705Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m705Dll/m705_prize.c src/REL/mp7/m705Dll/m705_recomp.c src/REL/mp7/m705Dll/m705_rt.c)
    partyboard_add_rel(m706dll FOLDER src/REL/mp7/m706Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m706Dll/m706_prize.c src/REL/mp7/m706Dll/m706_recomp.c src/REL/mp7/m706Dll/m706_rt.c)
    partyboard_add_rel(m707dll FOLDER src/REL/mp7/m707Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m707Dll/m707_recomp.c src/REL/mp7/m707Dll/m707_rt.c)
    partyboard_add_rel(m708dll FOLDER src/REL/mp7/m708Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m708Dll/m708_com.c src/REL/mp7/m708Dll/m708_recomp.c src/REL/mp7/m708Dll/m708_rt.c)
    partyboard_add_rel(m709dll FOLDER src/REL/mp7/m709Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m709Dll/m709_recomp.c src/REL/mp7/m709Dll/m709_rt.c)
    partyboard_add_rel(m710dll FOLDER src/REL/mp7/m710Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m710Dll/m710_bowser.c src/REL/mp7/m710Dll/m710_recomp.c src/REL/mp7/m710Dll/m710_rt.c)
    partyboard_add_rel(m711dll FOLDER src/REL/mp7/m711Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m711Dll/m711_recomp.c src/REL/mp7/m711Dll/m711_rt.c)
    partyboard_add_rel(m712dll FOLDER src/REL/mp7/m712Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m712Dll/m712_bowser.c src/REL/mp7/m712Dll/m712_prize.c src/REL/mp7/m712Dll/m712_recomp.c src/REL/mp7/m712Dll/m712_rt.c)
    partyboard_add_rel(m713dll FOLDER src/REL/mp7/m713Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m713Dll/m713_bowser.c src/REL/mp7/m713Dll/m713_prize.c src/REL/mp7/m713Dll/m713_recomp.c src/REL/mp7/m713Dll/m713_rt.c)
    partyboard_add_rel(m714dll FOLDER src/REL/mp7/m714Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m714Dll/m714_bowser.c src/REL/mp7/m714Dll/m714_prize.c src/REL/mp7/m714Dll/m714_recomp.c src/REL/mp7/m714Dll/m714_rt.c)
    partyboard_add_rel(m715dll FOLDER src/REL/mp7/m715Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m715Dll/m715_mic.c src/REL/mp7/m715Dll/m715_recomp.c src/REL/mp7/m715Dll/m715_rt.c)
    partyboard_add_rel(m716dll FOLDER src/REL/mp7/m716Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m716Dll/m716_mic.c src/REL/mp7/m716Dll/m716_recomp.c src/REL/mp7/m716Dll/m716_rt.c)
    partyboard_add_rel(m717dll FOLDER src/REL/mp7/m717Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m717Dll/m717_mic.c src/REL/mp7/m717Dll/m717_prize.c src/REL/mp7/m717Dll/m717_recomp.c src/REL/mp7/m717Dll/m717_rt.c)
    partyboard_add_rel(m719dll FOLDER src/REL/mp7/m719Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m719Dll/m719_dbg.c src/REL/mp7/m719Dll/m719_mic.c src/REL/mp7/m719Dll/m719_recomp.c src/REL/mp7/m719Dll/m719_rt.c)
    partyboard_add_rel(m720dll FOLDER src/REL/mp7/m720Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m720Dll/m720_bowser.c src/REL/mp7/m720Dll/m720_com.c src/REL/mp7/m720Dll/m720_dbg.c src/REL/mp7/m720Dll/m720_mic.c src/REL/mp7/m720Dll/m720_recomp.c src/REL/mp7/m720Dll/m720_rt.c)
    partyboard_add_rel(m721dll FOLDER src/REL/mp7/m721Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m721Dll/m721_bowser.c src/REL/mp7/m721Dll/m721_recomp.c src/REL/mp7/m721Dll/m721_rt.c)
    partyboard_add_rel(m722dll FOLDER src/REL/mp7/m722Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m722Dll/m722_bowser.c src/REL/mp7/m722Dll/m722_recomp.c src/REL/mp7/m722Dll/m722_rt.c)
    partyboard_add_rel(m723dll FOLDER src/REL/mp7/m723Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m723Dll/m723_bowser.c src/REL/mp7/m723Dll/m723_prize.c src/REL/mp7/m723Dll/m723_recomp.c src/REL/mp7/m723Dll/m723_rt.c)
    partyboard_add_rel(m724dll FOLDER src/REL/mp7/m724Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m724Dll/m724_bowser.c src/REL/mp7/m724Dll/m724_prize.c src/REL/mp7/m724Dll/m724_recomp.c src/REL/mp7/m724Dll/m724_rt.c)
    partyboard_add_rel(m725dll FOLDER src/REL/mp7/m725Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m725Dll/m725_bowser.c src/REL/mp7/m725Dll/m725_recomp.c src/REL/mp7/m725Dll/m725_rt.c)
    partyboard_add_rel(m726dll FOLDER src/REL/mp7/m726Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m726Dll/m726_bowser.c src/REL/mp7/m726Dll/m726_recomp.c src/REL/mp7/m726Dll/m726_rt.c)
    partyboard_add_rel(m727dll FOLDER src/REL/mp7/m727Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m727Dll/m727_recomp.c src/REL/mp7/m727Dll/m727_rt.c)
    partyboard_add_rel(m728dll FOLDER src/REL/mp7/m728Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m728Dll/m728_bowser.c src/REL/mp7/m728Dll/m728_prize.c src/REL/mp7/m728Dll/m728_recomp.c src/REL/mp7/m728Dll/m728_rt.c)
    partyboard_add_rel(m729dll FOLDER src/REL/mp7/m729Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m729Dll/m729_bowser.c src/REL/mp7/m729Dll/m729_mic.c src/REL/mp7/m729Dll/m729_recomp.c src/REL/mp7/m729Dll/m729_rt.c)
    partyboard_add_rel(m730dll FOLDER src/REL/mp7/m730Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m730Dll/m730_bowser.c src/REL/mp7/m730Dll/m730_mic.c src/REL/mp7/m730Dll/m730_recomp.c src/REL/mp7/m730Dll/m730_rt.c src/REL/mp7/m730Dll/m730_shims.c)
    partyboard_add_rel(m731dll FOLDER src/REL/mp7/m731Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m731Dll/m731_bowser.c src/REL/mp7/m731Dll/m731_mic.c src/REL/mp7/m731Dll/m731_recomp.c src/REL/mp7/m731Dll/m731_rt.c)
    partyboard_add_rel(m732dll FOLDER src/REL/mp7/m732Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m732Dll/m732_bowser.c src/REL/mp7/m732Dll/m732_mic.c src/REL/mp7/m732Dll/m732_recomp.c src/REL/mp7/m732Dll/m732_rt.c)
    partyboard_add_rel(m733dll FOLDER src/REL/mp7/m733Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m733Dll/m733_bowser.c src/REL/mp7/m733Dll/m733_pogo.c src/REL/mp7/m733Dll/m733_prize.c src/REL/mp7/m733Dll/m733_recomp.c src/REL/mp7/m733Dll/m733_rt.c)
    partyboard_add_rel(m734dll FOLDER src/REL/mp7/m734Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m734Dll/main.c)
    partyboard_add_rel(m735dll FOLDER src/REL/mp7/m735Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m735Dll/m735_bowser.c src/REL/mp7/m735Dll/m735_end.c src/REL/mp7/m735Dll/m735_recomp.c src/REL/mp7/m735Dll/m735_rt.c src/REL/mp7/m735Dll/m735_shims.c)
    partyboard_add_rel(m736dll FOLDER src/REL/mp7/m736Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m736Dll/main.c)
    partyboard_add_rel(m737dll FOLDER src/REL/mp7/m737Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m737Dll/m737_recomp.c src/REL/mp7/m737Dll/m737_rt.c src/REL/mp7/m737Dll/m737_shims.c)
    partyboard_add_rel(m738dll FOLDER src/REL/mp7/m738Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m738Dll/m738_extra.c src/REL/mp7/m738Dll/m738_prize.c src/REL/mp7/m738Dll/m738_recomp.c src/REL/mp7/m738Dll/m738_rt.c)
    partyboard_add_rel(m739dll FOLDER src/REL/mp7/m739Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m739Dll/m739_recomp.c src/REL/mp7/m739Dll/m739_rt.c src/REL/mp7/m739Dll/m739_shims.c)
    partyboard_add_rel(m740dll FOLDER src/REL/mp7/m740Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m740Dll/main.c)
    partyboard_add_rel(m741dll FOLDER src/REL/mp7/m741Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m741Dll/m741_recomp.c src/REL/mp7/m741Dll/m741_rt.c src/REL/mp7/m741Dll/m741_shims.c)
    partyboard_add_rel(m742dll FOLDER src/REL/mp7/m742Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m742Dll/m742_bowser.c src/REL/mp7/m742Dll/m742_prize.c src/REL/mp7/m742Dll/m742_recomp.c src/REL/mp7/m742Dll/m742_rt.c src/REL/mp7/m742Dll/m742_shims.c)
    partyboard_add_rel(m743dll FOLDER src/REL/mp7/m743Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m743Dll/main.c)
    partyboard_add_rel(m744dll FOLDER src/REL/mp7/m744Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m744Dll/m744_bowser.c src/REL/mp7/m744Dll/m744_dbg.c src/REL/mp7/m744Dll/m744_prize.c src/REL/mp7/m744Dll/m744_recomp.c src/REL/mp7/m744Dll/m744_rt.c src/REL/mp7/m744Dll/m744_shims.c)
    partyboard_add_rel(m745dll FOLDER src/REL/mp7/m745Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m745Dll/m745_recomp.c src/REL/mp7/m745Dll/m745_rt.c)
    partyboard_add_rel(m746dll FOLDER src/REL/mp7/m746Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m746Dll/m746_end.c src/REL/mp7/m746Dll/m746_recomp.c src/REL/mp7/m746Dll/m746_rt.c)
    partyboard_add_rel(m747dll FOLDER src/REL/mp7/m747Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m747Dll/m747_recomp.c src/REL/mp7/m747Dll/m747_result.c src/REL/mp7/m747Dll/m747_rt.c)
    partyboard_add_rel(m748dll FOLDER src/REL/mp7/m748Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m748Dll/m748_bowser.c src/REL/mp7/m748Dll/m748_recomp.c src/REL/mp7/m748Dll/m748_rt.c)
    partyboard_add_rel(m749dll FOLDER src/REL/mp7/m749Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m749Dll/m749_bowser.c src/REL/mp7/m749Dll/m749_recomp.c src/REL/mp7/m749Dll/m749_rt.c)
    partyboard_add_rel(m750dll FOLDER src/REL/mp7/m750Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m750Dll/m750_bowser.c src/REL/mp7/m750Dll/m750_recomp.c src/REL/mp7/m750Dll/m750_result.c src/REL/mp7/m750Dll/m750_rt.c)
    partyboard_add_rel(m751dll FOLDER src/REL/mp7/m751Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m751Dll/m751_com.c src/REL/mp7/m751Dll/m751_dbg.c src/REL/mp7/m751Dll/m751_recomp.c src/REL/mp7/m751Dll/m751_rt.c)
    partyboard_add_rel(m752dll FOLDER src/REL/mp7/m752Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m752Dll/m752_recomp.c src/REL/mp7/m752Dll/m752_rt.c)
    partyboard_add_rel(m753dll FOLDER src/REL/mp7/m753Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m753Dll/m753_recomp.c src/REL/mp7/m753Dll/m753_rt.c)
    partyboard_add_rel(m754dll FOLDER src/REL/mp7/m754Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m754Dll/m754_recomp.c src/REL/mp7/m754Dll/m754_result.c src/REL/mp7/m754Dll/m754_rt.c)
    partyboard_add_rel(m755dll FOLDER src/REL/mp7/m755Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m755Dll/m755_recomp.c src/REL/mp7/m755Dll/m755_result.c src/REL/mp7/m755Dll/m755_rt.c)
    partyboard_add_rel(m756dll FOLDER src/REL/mp7/m756Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m756Dll/m756_haze.c src/REL/mp7/m756Dll/m756_recomp.c src/REL/mp7/m756Dll/m756_rt.c)
    partyboard_add_rel(m757dll FOLDER src/REL/mp7/m757Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m757Dll/m757_bowser.c src/REL/mp7/m757Dll/m757_recomp.c src/REL/mp7/m757Dll/m757_rt.c)
    partyboard_add_rel(m758dll FOLDER src/REL/mp7/m758Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m758Dll/m758_dbg.c src/REL/mp7/m758Dll/m758_recomp.c src/REL/mp7/m758Dll/m758_rt.c)
    partyboard_add_rel(m759dll FOLDER src/REL/mp7/m759Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m759Dll/m759_dbg.c src/REL/mp7/m759Dll/m759_recomp.c src/REL/mp7/m759Dll/m759_result.c src/REL/mp7/m759Dll/m759_rt.c)
    partyboard_add_rel(m760dll FOLDER src/REL/mp7/m760Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m760Dll/m760_recomp.c src/REL/mp7/m760Dll/m760_rt.c)
    partyboard_add_rel(m761dll FOLDER src/REL/mp7/m761Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m761Dll/m761_recomp.c src/REL/mp7/m761Dll/m761_rt.c)
    partyboard_add_rel(m763dll FOLDER src/REL/mp7/m763Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m763Dll/m763_bowser.c src/REL/mp7/m763Dll/m763_recomp.c src/REL/mp7/m763Dll/m763_result.c src/REL/mp7/m763Dll/m763_rt.c)
    partyboard_add_rel(m764dll FOLDER src/REL/mp7/m764Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m764Dll/m764_bowser.c src/REL/mp7/m764Dll/m764_pad.c src/REL/mp7/m764Dll/m764_recomp.c src/REL/mp7/m764Dll/m764_result.c src/REL/mp7/m764Dll/m764_rt.c)
    partyboard_add_rel(m765dll FOLDER src/REL/mp7/m765Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m765Dll/m765_bowser.c src/REL/mp7/m765Dll/m765_recomp.c src/REL/mp7/m765Dll/m765_result.c src/REL/mp7/m765Dll/m765_rt.c)
    partyboard_add_rel(m766dll FOLDER src/REL/mp7/m766Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m766Dll/m766_bowser.c src/REL/mp7/m766Dll/m766_recomp.c src/REL/mp7/m766Dll/m766_result.c src/REL/mp7/m766Dll/m766_rt.c)
    partyboard_add_rel(m767dll FOLDER src/REL/mp7/m767Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m767Dll/m767_bowser.c src/REL/mp7/m767Dll/m767_recomp.c src/REL/mp7/m767Dll/m767_result.c src/REL/mp7/m767Dll/m767_rt.c)
    partyboard_add_rel(m768dll FOLDER src/REL/mp7/m768Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m768Dll/m768_bowser.c src/REL/mp7/m768Dll/m768_recomp.c src/REL/mp7/m768Dll/m768_result.c src/REL/mp7/m768Dll/m768_rt.c)
    partyboard_add_rel(m769dll FOLDER src/REL/mp7/m769Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m769Dll/m769_recomp.c src/REL/mp7/m769Dll/m769_result.c src/REL/mp7/m769Dll/m769_rt.c)
    partyboard_add_rel(m770dll FOLDER src/REL/mp7/m770Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m770Dll/m770_recomp.c src/REL/mp7/m770Dll/m770_result.c src/REL/mp7/m770Dll/m770_rt.c)
    partyboard_add_rel(m771dll FOLDER src/REL/mp7/m771Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m771Dll/m771_recomp.c src/REL/mp7/m771Dll/m771_result.c src/REL/mp7/m771Dll/m771_rt.c)
    partyboard_add_rel(m772dll FOLDER src/REL/mp7/m772Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m772Dll/m772_recomp.c src/REL/mp7/m772Dll/m772_result.c src/REL/mp7/m772Dll/m772_rt.c)
    partyboard_add_rel(m773dll FOLDER src/REL/mp7/m773Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m773Dll/m773_recomp.c src/REL/mp7/m773Dll/m773_result.c src/REL/mp7/m773Dll/m773_rt.c)
    partyboard_add_rel(m774dll FOLDER src/REL/mp7/m774Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m774Dll/m774_recomp.c src/REL/mp7/m774Dll/m774_result.c src/REL/mp7/m774Dll/m774_rt.c)
    partyboard_add_rel(m775dll FOLDER src/REL/mp7/m775Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m775Dll/m775_prize.c src/REL/mp7/m775Dll/m775_recomp.c src/REL/mp7/m775Dll/m775_rt.c src/REL/mp7/m775Dll/m775_shims.c)
    partyboard_add_rel(m776dll FOLDER src/REL/mp7/m776Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m776Dll/m776_recomp.c src/REL/mp7/m776Dll/m776_rt.c)
    partyboard_add_rel(m777dll FOLDER src/REL/mp7/m777Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m777Dll/m777_recomp.c src/REL/mp7/m777Dll/m777_rt.c)
    partyboard_add_rel(m778dll FOLDER src/REL/mp7/m778Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m778Dll/m778_bowser.c src/REL/mp7/m778Dll/m778_recomp.c src/REL/mp7/m778Dll/m778_rt.c)
    partyboard_add_rel(m779dll FOLDER src/REL/mp7/m779Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m779Dll/m779_bowser.c src/REL/mp7/m779Dll/m779_recomp.c src/REL/mp7/m779Dll/m779_rt.c)
    partyboard_add_rel(m780dll FOLDER src/REL/mp7/m780Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m780Dll/m780_recomp.c src/REL/mp7/m780Dll/m780_rt.c)
    partyboard_add_rel(m781dll FOLDER src/REL/mp7/m781Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m781Dll/m781_bowser.c src/REL/mp7/m781Dll/m781_recomp.c src/REL/mp7/m781Dll/m781_rt.c)
    partyboard_add_rel(m782dll FOLDER src/REL/mp7/m782Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m782Dll/m782_recomp.c src/REL/mp7/m782Dll/m782_rt.c)
    partyboard_add_rel(m783dll FOLDER src/REL/mp7/m783Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m783Dll/m783_bowser.c src/REL/mp7/m783Dll/m783_recomp.c src/REL/mp7/m783Dll/m783_rt.c)
    partyboard_add_rel(m784dll FOLDER src/REL/mp7/m784Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m784Dll/m784_recomp.c src/REL/mp7/m784Dll/m784_rt.c)
    partyboard_add_rel(m786dll FOLDER src/REL/mp7/m786Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m786Dll/m786_bowser.c src/REL/mp7/m786Dll/m786_recomp.c src/REL/mp7/m786Dll/m786_result.c src/REL/mp7/m786Dll/m786_rt.c)
    partyboard_add_rel(m788dll FOLDER src/REL/mp7/m788Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m788Dll/m788_aim.c src/REL/mp7/m788Dll/m788_mic.c src/REL/mp7/m788Dll/m788_recomp.c src/REL/mp7/m788Dll/m788_rt.c)
    partyboard_add_rel(m789dll FOLDER src/REL/mp7/m789Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m789Dll/m789_bowser.c src/REL/mp7/m789Dll/m789_recomp.c src/REL/mp7/m789Dll/m789_rt.c)
    partyboard_add_rel(m790dll FOLDER src/REL/mp7/m790Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m790Dll/m790_bowser.c src/REL/mp7/m790Dll/m790_recomp.c src/REL/mp7/m790Dll/m790_rt.c)
    partyboard_add_rel(m791dll FOLDER src/REL/mp7/m791Dll ERA_LIB mp7lib EXTRA_INCS src/REL/mp7/lib SOURCES src/REL/mp7/m791Dll/m791_bowser.c src/REL/mp7/m791Dll/m791_recomp.c src/REL/mp7/m791Dll/m791_rt.c)
    partyboard_add_rel(m1001dll FOLDER src/REL/mp10/m1001Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1001Dll/m1001.c)
    partyboard_add_rel(m1002dll FOLDER src/REL/mp10/m1002Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1002Dll/m1002.c)
    partyboard_add_rel(m1003dll FOLDER src/REL/mp10/m1003Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1003Dll/m1003.c)
    partyboard_add_rel(m1004dll FOLDER src/REL/mp10/m1004Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1004Dll/m1004.c)
    partyboard_add_rel(m1005dll FOLDER src/REL/mp10/m1005Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1005Dll/m1005.c)
    partyboard_add_rel(m1006dll FOLDER src/REL/mp10/m1006Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1006Dll/m1006.c)
    partyboard_add_rel(m1007dll FOLDER src/REL/mp10/m1007Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1007Dll/m1007.c)
    partyboard_add_rel(m1008dll FOLDER src/REL/mp10/m1008Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1008Dll/m1008.c)
    partyboard_add_rel(m1009dll FOLDER src/REL/mp10/m1009Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1009Dll/m1009.c)
    partyboard_add_rel(m1010dll FOLDER src/REL/mp10/m1010Dll ERA_LIB mp10lib EXTRA_INCS src/REL/mp10/lib SOURCES src/REL/mp10/m1010Dll/m1010.c)
endmacro()
