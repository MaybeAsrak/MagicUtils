#pragma once

class Settings
{
public:
    using bSetting = AutoTOML::bSetting;
    using iSetting = AutoTOML::iSetting;
    using sSetting = AutoTOML::sSetting;
    using fSetting = AutoTOML::fSetting;

    static inline bSetting CreatureWeaponSpeed{ "Patches", "CreatureWeaponSpeed", true };
    static inline bSetting CreatureWeaponSpeedBaseValueZero{"Patches", "CreatureWeaponSpeedBaseValueZero", false};
    static inline bSetting CreatureWeaponSpeedDefaultMessage{"Patches", "CreatureWeaponSpeedDefaultMessage", true};

    static inline bSetting ShowCostsInMagicMenu{"Patches", "ShowCostsInMagicMenu", true};
    static inline fSetting CreatureWeaponSpeedMinimum{"Patches", "CreatureWeaponSpeedMinimum", 0.25f};
    static inline sSetting BaseAttackSpeedAbility{"Patches", "BaseAttackSpeedAbility", ""};
    static inline bSetting MultiHitFix{"Patches", "MultiHitFix", true};
    static inline fSetting PowerAttackingForcedMovement{"Patches", "PowerAttackingForcedMovement", 75.0f};



    static inline bSetting WhirlwindSprint{"Patches", "WhirlwindSprint", true};
    static inline fSetting ProjectileSlowZone{"Patches", "ProjectileSlowZone", 50.0f};
    static inline bSetting MovementSpeedFix{"Patches", "MovementSpeedFix", true};
    static inline bSetting VariableNPC{"Patches", "VariableNPC", true};
    static inline fSetting VariableNPCweaponspeed{"Patches", "VariableNPCweaponspeed", 10.0f};
    static inline fSetting VariableNPCmovementspeed{"Patches", "VariableNPCmovementspeed", 10.0f};
    static inline bSetting BowEnchantFix{"Patches", "BowEnchantFix", true};
    static inline bSetting PowerAttackEnchant{"Patches", "PowerAttackEnchant", true};
    static inline fSetting PowerAttackEnchantBaseMag{"Patches", "PowerAttackEnchantBaseMag", 2.0f};
    static inline bSetting PowerAttackEnchantNPCs{"Patches", "PowerAttackEnchantNPCs", true};
    static inline bSetting PowerAttackEnchantRequiresPerk{"Patches", "PowerAttackEnchantRequiresPerk", false};
    static inline fSetting PowerAttackEnchantExtraCost{"Patches", "PowerAttackEnchantExtraCost", 0.0f};
    static inline fSetting PowerAttackEnchantMagickaShare{"Patches", "PowerAttackEnchantMagickaShare", 0.0f};
    static inline bSetting UseVanillaAV{"Patches", "UseVanillaAV", true};   

    static inline bSetting CastingDrainsStamina{"Patches", "CastingDrainsStamina", false};   
    static inline fSetting BaseStaminaSpellCost{"Patches", "BaseStaminaSpellCost", 5.0f};   
    static inline fSetting MaxStaminaSpellCost{"Patches", "MaxStaminaSpellCost", 25.0f};   

    static inline bSetting ProgressiveStaminaDebuffs{"Patches", "ProgressiveStaminaDebuffs", false};   
    static inline fSetting ProgressiveStaminaDebuffStartValue{"Patches", "ProgressiveStaminaDebuffStartValue", 40.0f};   
    static inline fSetting ScalingAttackSpeedMinValue{"Patches", "ScalingAttackSpeedMinValue", 0.0f};   
    static inline fSetting ScalingAttackSpeedMaxValue{"Patches", "ScalingAttackSpeedMaxValue", 0.25f};   
    static inline fSetting ScalingMovementSpeedMinValue{"Patches", "ScalingMovementSpeedMinValue", 0.0f};
    static inline fSetting ScalingMovementSpeedMaxValue{"Patches", "ScalingMovementSpeedMaxValue", 85.0f};   
    static inline fSetting ScalingStaminaRegenMinValue{"Patches", "ScalingStaminaRegenMinValue", 0.0f};
    static inline fSetting ScalingStaminaRegenMaxValue{"Patches", "ScalingStaminaRegenMaxValue", 50.0f};   
    static inline fSetting ScalingAttackDamageMinValue{"Patches", "ScalingAttackDamageMinValue", 0.0f};
    static inline fSetting ScalingAttackDamageMaxValue{"Patches", "ScalingAttackDamageMaxValue", 0.5f};   
    static inline fSetting ScalingSpellCostMinValue{"Patches", "ScalingSpellCostMinValue", 0.0f};
    static inline fSetting ScalingSpellCostMaxValue{"Patches", "ScalingSpellCostMaxValue", 25.0f};   
       
      
       
      






    //static inline bSetting RequiresPerk{ "Settings", "RequiresPerk", false };
    //static inline iSetting RequiredPerkID{ "Settings", "RequiredPerkID", 0xBEE97 };
    //static inline sSetting RequiredPerkModName{ "Settings", "RequiredPerkModName", "Skyrim.esm" };

    static bool load_config(const std::string& a_path)
    {
        try {
            const auto table = toml::parse_file(a_path);

            const auto& settings = ISetting::get_settings();

            for (const auto& setting : settings) {
                try {
                    setting->load(table);
                } catch (const std::exception& e) {
                    SKSE::log::warn("aTweaks.toml {}", e.what());
                }
            }
        } catch (const toml::parse_error& e) {
            SKSE::log::error("aTweaks.toml: {}", e.description());
            //std::ostringstream ss;
            //ss
            //    << "Error parsing file \'" << *e.source().path
            //    << "\':\n"
            //    << e.description()
            //    << "\n  (" << e.source().begin << ")\n";
            //logs::error(fmt::runtime(ss.str()));
            return false;
        }
        return true;
    }
private:
    using ISetting = AutoTOML::ISetting;

    Settings();   
};