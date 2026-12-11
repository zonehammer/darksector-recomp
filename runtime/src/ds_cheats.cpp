// Dark Sector testing cheats: the game's own GodMode and InfiniteAmmo console
// variables (left in from development, with a hidden cheat menu).
//
// Both are bool variables made by static initialisers (sub_82C7CCC0 for
// "GodMode", the next one for "InfiniteAmmo"): objects at 0x82D24170 and
// 0x82D241E4, value byte at +112. The game asks for them through a global
// debug-settings object (static instance at 0x82D5FFD0, vtable 0x8202FCF0):
// sub_82589C20 is IsGodMode and sub_82589CD0 IsInfiniteAmmo, each
// "CheatsAllowed() && variable". CheatsAllowed (vtable +220, sub_82719E60)
// is hard-wired to false in the retail game, so the variables alone do
// nothing: the two getters are overridden below to answer yes while the option
// is on, and run the game's own code otherwise.
//
// ApplyCheats runs once per frame (VdSwap) and also sets the variables, so
// the game's hidden cheat menu shows the same state.
#include "game.h"
#if GAME_DS
#include "kernel/kernel.h"
#include "options.h"
#include "photo.h"
#include "ppc_context.h"
#include <cstring>

namespace wet::cheats
{
    namespace
    {
        constexpr uint32_t kGodMode = 0x82D24170 + 112;
        constexpr uint32_t kInfiniteAmmo = 0x82D241E4 + 112;
        int s_lastGod = -1, s_lastAmmo = -1;

        void StF32(uint32_t addr, float v)
        {
            uint32_t bits;
            std::memcpy(&bits, &v, 4);
            St32(addr, bits);
        }

        void Apply(uint32_t addr, bool on, int& last, const char* name)
        {
            if (on)
                St8(addr, 1);
            if (int now = on ? 1 : 0; now != last)
            {
                if (!on)
                    St8(addr, 0);
                if (last != -1)
                    photo::SetToast(std::string(name) + (on ? " on" : " off"));
                Log("Cheats: %s %s", name, on ? "on" : "off");
                last = now;
            }
        }
    }

    // Graphics.FOV (made by sub_82C81A10: object 0x82D298C0, float at
    // +112, default 65): the camera's field of view, read wherever the
    // camera builds its projection. Written while it differs from the game's
    // own 65, and once more when set back.
    namespace
    {
        constexpr uint32_t kFov = 0x82D298C0 + 112;
        int s_lastFov = 65;
        void ApplyFov()
        {
            int fov = options::CameraFov();
            if (fov != 65)
                StF32(kFov, float(fov));
            if (fov != s_lastFov)
            {
                if (fov == 65)
                    StF32(kFov, 65.0f);
                Log("Camera: field of view %d", fov);
                s_lastFov = fov;
            }
        }
    }

    // More development switches, found from their names in the xex (the
    // static initialiser passes the name, then the object, to sub_821923B0).
    // All read the value byte straight from the object (+112), with no
    // CheatsAllowed check, except AI.ShowNpcHealth, which has a getter like
    // GodMode (sub_82589D80, overridden below).
    //  - AI.ShowNpcHealth        0x82D12484: health bars over enemies.
    //  - Game.TripleWield        0x82D243B4: read when picking up a weapon
    //                            (sub_825028xx): keep a third gun.
    //  - Game.UseLaser           0x82D5515C: a laser from the gun's barrel.
    //  - AI.NoSpawnAI            0x82D8B2B8: the AI spawners skip their spawns.
    //  - Game.ShowStun           0x82D60F4C: shows the stun state over enemies.
    //  - Game.ForceBrutalDifficulty 0x82D60304: sub_8258BC10 sets difficulty 5
    //                            (Brutal) when a game starts or loads.
    // Delta.SpeedMultiplier (0x82D8C9D8, float) scales the game's frame time.
    namespace
    {
        constexpr uint32_t kCheatValue[options::kCheatCount] = {
            0x82D12484 + 112, 0x82D243B4 + 112, 0x82D5515C + 112,
            0x82D8B2B8 + 112, 0x82D60F4C + 112, 0x82D60304 + 112,
        };
        constexpr const char* kCheatName[options::kCheatCount] = {
            "Enemy health bars", "Triple wield", "Laser sight", "No enemy spawns", "Show stun", "Brutal difficulty",
        };
        int s_lastCheat[options::kCheatCount] = { -1, -1, -1, -1, -1, -1 };

        constexpr uint32_t kGameSpeed = 0x82D8C9D8 + 112;
        int s_lastSpeed = 100;
        void ApplySpeed()
        {
            int speed = options::GameSpeed();
            if (speed != 100)
                StF32(kGameSpeed, speed / 100.0f);
            if (speed != s_lastSpeed)
            {
                if (speed == 100)
                    StF32(kGameSpeed, 1.0f);
                photo::SetToast("Game speed " + std::to_string(speed) + "%");
                Log("Cheats: game speed %d%%", speed);
                s_lastSpeed = speed;
            }
        }
    }

    void ApplyCheats()
    {
        ApplyFov();
        Apply(kGodMode, options::GodMode(), s_lastGod, "God mode");
        Apply(kInfiniteAmmo, options::InfiniteAmmo(), s_lastAmmo, "Infinite ammo");
        for (int i = 0; i < options::kCheatCount; i++)
            Apply(kCheatValue[i], options::CheatOn(i), s_lastCheat[i], kCheatName[i]);
        ApplySpeed();
    }
}

extern "C" void __imp__sub_82589C20(PPCContext& ctx, uint8_t* base);
extern "C" void __imp__sub_82589CD0(PPCContext& ctx, uint8_t* base);
extern "C" void __imp__sub_82589D80(PPCContext& ctx, uint8_t* base);

// ShowNpcHealth(): "CheatsAllowed() && AI.ShowNpcHealth", like IsGodMode.
PPC_FUNC(sub_82589D80)
{
    if (wet::options::CheatOn(wet::options::kCheatEnemyHealth))
    {
        ctx.r3.u64 = 1;
        return;
    }
    __imp__sub_82589D80(ctx, base);
}

// IsGodMode(): yes while the god_mode option is on.
PPC_FUNC(sub_82589C20)
{
    if (wet::options::GodMode())
    {
        static bool logged = false;
        if (!logged)
        {
            logged = true;
            wet::Log("Cheats: the game checked god mode - on");
        }
        ctx.r3.u64 = 1;
        return;
    }
    __imp__sub_82589C20(ctx, base);
}

// IsInfiniteAmmo(): yes while the infinite_ammo option is on.
PPC_FUNC(sub_82589CD0)
{
    if (wet::options::InfiniteAmmo())
    {
        static bool logged = false;
        if (!logged)
        {
            logged = true;
            wet::Log("Cheats: the game checked infinite ammo - on");
        }
        ctx.r3.u64 = 1;
        return;
    }
    __imp__sub_82589CD0(ctx, base);
}
#endif
