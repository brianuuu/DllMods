#pragma once

class Configuration
{

public:
    // Update files:
    // Dependencies\Sonic06DefinitiveExperienceAPI.h
    // Source\STH2006Project\Objects\cmn\Hint.cpp
    // Source\Sonic06HUD\CustomHUD.cpp
    enum ModelType
    {
        Sonic = 0,
        SonicElise,
        Blaze,
        Shadow,
    };

    enum LanguageType
    {
        English = 0,
        Japanese,
    };

    enum RunResultType
    {
        Disable = 0,
        EnableAll,
        STH2006,
        Custom
    };

    enum ShadowMovesetType
    {
        Normal = 0,
        Vehicles,
        Weapons,
        Gens,
    };

    // General
    static bool m_usingSTH2006Project;
    static ModelType m_model;

    // Camera
    static bool m_camera;
    static bool m_cameraInvertX;
    static bool m_cameraInvertY;

    // Physics
    static bool m_physics;
    static bool m_characterMoveset;
    static bool m_noCursor;
    static bool m_noTrick;

    // Sonic
    struct Sonic
    {
        static bool m_rapidSpindash;
        static RunResultType m_run;
        static std::vector<std::string> m_runStages;
        static bool m_unlimitedGauge;
        static bool m_gemsEnabled;
    };

    // Shadow
    struct Shadow
    {
        static ShadowMovesetType m_moveset;
        static bool m_chaosBlastCamera;
        static bool m_antiGravity;
        static bool m_floatBoost;
        static bool m_gliderInvert;
    };

    // Debug
    struct Debug
    {
        static bool m_shadowInfiniteAmmo;
    };

    static std::string GetVersion() { return "SHC2025"; }
    static bool load(const std::string& rootPath);
    static bool loadPostInit();
};
