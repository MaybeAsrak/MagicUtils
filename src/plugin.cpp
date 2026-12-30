
#include "include\Settings.h"

#include "include\PerkEntryPointExtenderAPI.h"


class Serialization {
public:
    Serialization() = default;
    Serialization(const Serialization&) = delete;
    Serialization(Serialization&&) = delete;

    ~Serialization() = default;

    Serialization& operator=(const Serialization&) = delete;
    Serialization& operator=(Serialization&&) = delete;

    mutable std::mutex lock;

    std::unordered_map<int, RE::ActorValue> collection;
    float movementangle = 90.0f;
    // std::vector<RE::ActiveEffect*> LastCastEffect;
    
    static auto GetSingleton() -> Serialization* {
        static Serialization singleton;
        return std::addressof(singleton);
    }
    static auto GetGlobalValue(int a_value) -> RE::ActorValue {
        return Serialization::GetSingleton()->collection[a_value];
    }

    static void SetGlobalValue(int a_value, RE::ActorValue a_amount) {
        Serialization::GetSingleton()->collection[a_value] = (a_amount);
    }

        static auto GetMovementAngle() -> float {
        return Serialization::GetSingleton()->movementangle;
    }
        static auto SetMovementAngle(float a_value)  { Serialization::GetSingleton()->movementangle = a_value;
        }


    // static void MultGlobalValue(int a_value, float a_amount) {
    //     Serialization::GetSingleton()->collection[a_value] =
    //         Serialization::GetSingleton()->collection[a_value] * (a_amount);
    // }

    // static void DivideGlobalValue(int a_value, float a_amount) {
    //     Serialization::GetSingleton()->collection[a_value] =
    //         Serialization::GetSingleton()->collection[a_value] / (a_amount);
    // }

    // static void AddGlobalValue(int a_value, float a_amount) {
    //     Serialization::GetSingleton()->collection[a_value] =
    //         (Serialization::GetSingleton()->collection[a_value] + (a_amount));
};

[[nodiscard]] inline RE::BShkbAnimationGraph* GetActorFromHkbCharacter(RE::hkbCharacter* a_hkbCharacter) {
    if (a_hkbCharacter) {
         RE::BShkbAnimationGraph* animGraph =
            SKSE::stl::adjust_pointer<RE::BShkbAnimationGraph>(a_hkbCharacter, -0xC0);
        return animGraph;
    }

    return nullptr;
}
[[nodiscard]] inline RE::Actor* GetActorFromMagicTarget(RE::MagicTarget* a_MT) {
    if (a_MT) {
        RE::Actor* a_actor = SKSE::stl::adjust_pointer<RE::Actor>(a_MT, -0x0A0);
        return a_actor;
    }

    return nullptr;
}


static float* g_deltaTime = (float*)RELOCATION_ID(523660, 410199).address();          // 2F6B948, 30064C8
static float* g_deltaTimeRealTime = (float*)RELOCATION_ID(523661, 410200).address();  // 2F6B94C, 30064CC

static RE::ActorValue LookupActorValueByName(const char* av_name) {
    // SE: 0x3E1450, AE: 0x3FC5A0, VR: ---
    using func_t = decltype(&LookupActorValueByName);
    REL::Relocation<func_t> func{REL::RelocationID(26570, 27203)};
    return func(av_name);
}

static RE::BGSAttackData* GetAttackData(RE::Actor* a_actor) {
    auto* process = a_actor ? a_actor->GetActorRuntimeData().currentProcess : nullptr;
    return process && process->high ? process->high->attackData.get() : nullptr;
}

static float GetTimeScale(RE::Actor* a_actor, std::initializer_list<std::uint8_t> a_channels,
                          std::initializer_list<RE::ActorValue> a_values) {
    float scale = 1.0f;
    if (a_actor->HasPerkEntries(RE::PerkEntryPoint::kModPercentBlocked)) {
        for (const auto channel : a_channels) {
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModPercentBlocked, a_actor, &scale, "TimeScale", channel, {});
        }
    }
    if (*Settings::UseVanillaAV) {
        for (const auto value : a_values) {
            scale *= a_actor->AsActorValueOwner()->GetActorValue(value) / 100.0f;
        }
    }
    return std::isfinite(scale) ? std::max(scale, 0.0f) : 1.0f;
}
void CastSpellsPerk(const std::vector<RE::SpellItem*>& a_spells, RE::Actor* caster, RE::Actor* Target) {
    if (!caster || !Target) return;
    for (auto* spell : a_spells) {
        if (!spell) continue;
        if (spell->IsPermanent()) {
            Target->AddSpell(spell);
        } else if (auto* magicCaster = caster->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)) {
            magicCaster->CastSpellImmediate(spell, false, Target, 1.0f, false, 0.0f, nullptr);
        }
    }
}
void CastSpellsTarget(int num, RE::Actor* caster, RE::Actor* Target) {

    std::vector<RE::SpellItem*> vecSpells;
    RE::HandleEntryPoint(RE::PerkEntryPoint::kApplyBashingSpell, caster, &vecSpells, "CastSpell", num, {Target});
    CastSpellsPerk(vecSpells, caster, Target);

}

void CastSpellsWeapon(int num, RE::Actor* caster, RE::TESObjectWEAP* weapon, RE::Actor* Target) {
    std::vector<RE::SpellItem*> vecSpells;
    RE::HandleEntryPoint(RE::PerkEntryPoint::kApplyCombatHitSpell, caster, &vecSpells, "CastSpell", num, {weapon, Target});
    CastSpellsPerk(vecSpells, caster, Target);
}



bool IsCurrentAnimSubString(std::string_view a_path, std::string_view a_text) {
    if (const auto slash = a_path.rfind('\\'); slash != std::string_view::npos) a_path.remove_prefix(slash + 1);
    return a_path.contains(a_text);
}
bool IsCurrentAnimExactString(std::string anim_name, std::string str_check) {
    std::reverse(anim_name.begin(), anim_name.end());
    auto result = anim_name.find("\\");
    auto flippedname = anim_name.substr(4, result - 4);
    std::reverse(flippedname.begin(), flippedname.end());

    if (flippedname.c_str() == str_check.c_str()) {
        return true;
    } else
        return false;
}


bool IsAnimPlaying(RE::TESObjectREFR* a_thisObj, std::string test) {

    auto ToClipGenerator = [](RE::hkbNode* a_node) -> RE::hkbClipGenerator* {
        if (a_node && a_node->GetClassType()) {
            if (_strcmpi(a_node->GetClassType()->name, "hkbClipGenerator") == 0)
                return skyrim_cast<RE::hkbClipGenerator*>(a_node);

            //if (_strcmpi(a_node->GetClassType()->name, "BSSynchronizedClipGenerator") == 0) {
            //    auto syncClip = skyrim_cast<RE::BSSynchronizedClipGenerator*>(a_node);
            //    if (syncClip) return syncClip->clipGenerator;
            //}
        }

        return nullptr;
    };

    if (a_thisObj) {
        RE::BSAnimationGraphManagerPtr graphMgr;
        if (a_thisObj->GetAnimationGraphManager(graphMgr) && graphMgr) {
            for (const auto project : graphMgr->graphs) {
                auto behaviourGraph = project ? project->behaviorGraph : nullptr;
                auto activeNodes = behaviourGraph ? behaviourGraph->activeNodes : nullptr;
                if (activeNodes) {
                    for (auto nodeInfo : *activeNodes) {
                        auto nodeClone = nodeInfo.nodeClone;
                        if (nodeClone && nodeClone->GetClassType()) {
                            auto clipGenrator = ToClipGenerator(nodeClone);
                            if (clipGenrator) {
                                if (strstr(clipGenrator->animationName.c_str(), test.c_str())) {
                                    return true;
                                }
                            }
                        }
                        }
                    }
                }
            }
        }
    return false;
}

uint32_t get_implicit_id_event(RE::hkbBehaviorGraph* graph, const char* name) {
    if (graph && graph->data && graph->data->stringData) {
        const auto& names = graph->data->stringData->eventNames;
        for (std::int32_t i = 0; i < names.size(); i++) {
            const char* eventName = names[i].c_str();
            if (eventName && !std::strcmp(eventName, name)) return i;
        }
    }
    return static_cast<uint32_t>(RE::hkbEventBase::SystemEventIDs::kNull);
}
float GetEffectiveCastSpeed(RE::ActorMagicCaster* a_AMC, RE::Actor* a,float perkfactor) {

        float workingperkfactor = perkfactor;
        auto source = a_AMC->GetCastingSource();
        RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "CastTime", 2, {a_AMC->currentSpell}); // Channel 2 will be the all purpose channel for everything

        if (source == RE::MagicSystem::CastingSource::kRightHand) {
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "CastTime", 3, {a_AMC->currentSpell}); // Channel 3 will be the Right Hand Channel
        } else if (source == RE::MagicSystem::CastingSource::kLeftHand) {
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "CastTime", 4, {a_AMC->currentSpell}); // Channel 4 will be the Left Hand Channel
        }

        return workingperkfactor;

}


float GetEffectiveConcentrationSpeed(RE::ActorMagicCaster* a_AMC, RE::Actor* a, float perkfactor) {
        float workingperkfactor = perkfactor;
        auto source = a_AMC->GetCastingSource();
        RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "ConcentrationTime", 2,
                             {a_AMC->currentSpell});  // Channel 2 will be the all purpose channel for everything

        if (source == RE::MagicSystem::CastingSource::kRightHand) {
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "ConcentrationTime", 3,
                                 {a_AMC->currentSpell});  // Channel 3 will be the Right Hand Channel
        } else if (source == RE::MagicSystem::CastingSource::kLeftHand) {
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "ConcentrationTime", 4,
                                 {a_AMC->currentSpell});  // Channel 4 will be the Left Hand Channel
        }

        return workingperkfactor;
}


float GetEffectiveDualCast(RE::ActorMagicCaster* a_AMC, RE::Actor* a, float perkfactor) {
        float workingperkfactor = perkfactor;
        RE::MagicItem* currentspell = a_AMC->currentSpell;
        auto source = a_AMC->GetCastingSource();
        if (source == RE::MagicSystem::CastingSource::kRightHand) {
            if (!a_AMC->currentSpell) {
                 currentspell = a->GetActorRuntimeData().selectedSpells[1];
            }
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "DualCast", 3,
                                 {currentspell});  // Channel 3 will be the Right Hand Channel
        } else if (source == RE::MagicSystem::CastingSource::kLeftHand) {
            if (!a_AMC->currentSpell) {
                 currentspell = a->GetActorRuntimeData().selectedSpells[0];
            }
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "DualCast", 4,
                                 {currentspell});  // Channel 4 will be the Left Hand Channel
        }
        RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &workingperkfactor, "DualCast", 2,
            {currentspell});  // Channel 2 will be the all purpose channel for everything
        return workingperkfactor;
}

float GetCastResourceCost(RE::Actor* a, RE::MagicItem* a_spell, const char* a_keyword, std::uint8_t a_channel,
                          bool a_needsKeyword, bool a_dual) {
    float cost = 0.0f;
    for (auto* effect : a_spell->effects) {
        if (effect && effect->baseEffect && effect->baseEffect->ContainsKeywordString(a_keyword)) {
            cost = effect->GetMagnitude();
        }
    }
    if (cost <= 0.0f && a_needsKeyword) return 0.0f;
    if (a_dual) cost = RE::MagicFormulas::CalcDualCastCost(cost);
    RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &cost, "SpellCosts", a_channel, {a_spell});
    return cost;
}

float GetCastStaminaCost(RE::Actor* a, RE::MagicItem* a_spell, bool a_dual) {
    return GetCastResourceCost(a, a_spell, "MagicResourceStamina", 3, true, a_dual);
}

float GetCastHealthCost(RE::Actor* a, RE::MagicItem* a_spell, bool a_dual) {
    const bool stream = a_spell->GetCastingType() == RE::MagicSystem::CastingType::kConcentration;
    return GetCastResourceCost(a, a_spell, "MagicResourceHealth", 4, stream, a_dual);
}

float GetSkillStaminaCost(RE::Actor* a, RE::MagicItem* a_spell) {
    if (!*Settings::CastingDrainsStamina) return 0.0f;
    const auto* effect = a_spell->GetCostliestEffectItem();
    const auto skill = effect && effect->baseEffect ? effect->baseEffect->GetMinimumSkillLevel() : 0;
    if (!skill) return 0.0f;
    float cost = static_cast<float>(skill * *Settings::MaxStaminaSpellCost / 100.0 + *Settings::BaseStaminaSpellCost);
    RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &cost, "CastSpell", 20, {a_spell});
    return cost;
}

bool CanPayCast(RE::Actor* a, float a_stamina, float a_health) {
    auto* values = a->AsActorValueOwner();
    const char* refusal = nullptr;
    if (a_stamina > 0.0f && a_stamina >= values->GetActorValue(RE::ActorValue::kStamina)) {
        refusal = "Not enough stamina to cast this spell";
    } else if (a_health > 0.0f && a_health >= values->GetActorValue(RE::ActorValue::kHealth)) {
        refusal = "Not enough health to cast this spell";
    }
    if (refusal) RE::SendHUDMessage::ShowHUDMessage(refusal, nullptr, true);
    return !refusal;
}

void PayCast(RE::Actor* a, RE::ActorValue a_value, float a_cost, float a_keep) {
    const float paid = std::min(a_cost, a->AsActorValueOwner()->GetActorValue(a_value) - a_keep);
    if (paid > 0.0f) {
        a->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, a_value, -paid);
    }
}
struct Hooks {
    struct Update {
        static void thunk(RE::ActorMagicCaster* a_AMC, float a_deltatime) {
            auto* a = a_AMC->GetCasterAsActor();
            auto* spell = a_AMC->currentSpell;
            const auto source = a_AMC->GetCastingSource();
            const auto state = a_AMC->state.get();
            const bool hand = source == RE::MagicSystem::CastingSource::kRightHand ||
                              source == RE::MagicSystem::CastingSource::kLeftHand;

            if (a && spell && hand) {
                if (state == RE::MagicCaster::State::kUnk02) {
                    a_deltatime *= std::max(0.05f, GetEffectiveCastSpeed(a_AMC, a, 1.0f));
                } else if (state == RE::MagicCaster::State::kCasting && a->IsPlayerRef() &&
                           spell->GetCastingType() == RE::MagicSystem::CastingType::kConcentration) {
                    const float stamina = GetCastStaminaCost(a, spell, a_AMC->GetIsDualCasting()) * a_deltatime;
                    const float health = GetCastHealthCost(a, spell, a_AMC->GetIsDualCasting()) * a_deltatime;
                    if (!CanPayCast(a, stamina, health)) {
                        a_AMC->InterruptCast(false);
                        return;
                    }
                    PayCast(a, RE::ActorValue::kStamina, stamina, 0.0f);
                    PayCast(a, RE::ActorValue::kHealth, health, 0.0f);
                }
            }
            func(a_AMC, a_deltatime);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct DualCasting {
        static bool thunk(RE::ActorMagicCaster* a_AMC) {
            auto a = a_AMC->GetCasterAsActor();
            auto source = a_AMC->GetCastingSource();
            float dualcastfactor = 1.00f;
            if (source == RE::MagicSystem::CastingSource::kRightHand || source == RE::MagicSystem::CastingSource::kLeftHand) {
                //RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a, &dualcastfactor, "DualCast", 2,
                //                     {a_AMC->currentSpell});
                dualcastfactor = GetEffectiveDualCast(a_AMC, a, dualcastfactor);
                if (dualcastfactor >= 5) {
                    //a_AMC->flags.set(RE::ActorMagicCaster::Flags::kDualCasting);
                    return true;
                }
            }
            return func(a_AMC);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct StartChargingHook {
        static bool thunk(RE::ActorMagicCaster* a_AMC) {
            auto* a = a_AMC->GetCasterAsActor();
            std::vector<RE::SpellItem*> spells;
            RE::HandleEntryPoint(RE::PerkEntryPoint::kApplyReanimateSpell, a, &spells, "CastSpell", 13,
                                 {a_AMC->currentSpell, a});
            CastSpellsPerk(spells, a, a);
            return func(a_AMC);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct FinishChargingHook {
        static void thunk(RE::ActorMagicCaster* a_AMC) {
            auto a = a_AMC->GetCasterAsActor();
            auto source = a_AMC->GetCastingSource();
           // RE::ConsoleLog::GetSingleton()->Print("FinishCharge!");
            func(a_AMC);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct StartCastingHook {
        static void thunk(RE::ActorMagicCaster* a_AMC) {
            auto* a = a_AMC->GetCasterAsActor();
            auto* spell = a_AMC->currentSpell;

            if (a && spell) {
                if (a->IsPlayerRef() && spell->GetCastingType() != RE::MagicSystem::CastingType::kConcentration &&
                    !CanPayCast(a, GetCastStaminaCost(a, spell, a_AMC->GetIsDualCasting()), GetCastHealthCost(a, spell, a_AMC->GetIsDualCasting()))) {
                    a_AMC->InterruptCast(true);
                    return;
                }
                std::vector<RE::SpellItem*> spells;
                RE::HandleEntryPoint(RE::PerkEntryPoint::kApplyReanimateSpell, a, &spells, "CastSpell", 15, {spell, a});
                CastSpellsPerk(spells, a, a);
            }
            func(a_AMC);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct SpellCastHook {
        static bool IsCast(RE::ActorMagicCaster* a_AMC, RE::MagicItem* a_spell) {
            if (a_AMC->GetCastingSource() == RE::MagicSystem::CastingSource::kInstant) return false;
            switch (a_spell->GetSpellType()) {
                case RE::MagicSystem::SpellType::kSpell:
                case RE::MagicSystem::SpellType::kPower:
                case RE::MagicSystem::SpellType::kLesserPower:
                case RE::MagicSystem::SpellType::kVoicePower:
                case RE::MagicSystem::SpellType::kStaffEnchantment:
                case RE::MagicSystem::SpellType::kScroll:
                    return true;
                default:
                    return false;
            }
        }

        static void thunk(RE::ActorMagicCaster* a_AMC, bool a_doCast, std::uint32_t a_targetCount,
                          RE::MagicItem* a_spell) {
            auto* a = a_AMC->GetCasterAsActor();
            auto* spell = a_spell ? a_spell : a_AMC->currentSpell;

            if (a_doCast && a && spell && IsCast(a_AMC, spell)) {
                if (a->IsPlayerRef() && spell->GetCastingType() != RE::MagicSystem::CastingType::kConcentration) {
                    PayCast(a, RE::ActorValue::kStamina, GetCastStaminaCost(a, spell, a_AMC->GetIsDualCasting()), 0.0f);
                    PayCast(a, RE::ActorValue::kHealth, GetCastHealthCost(a, spell, a_AMC->GetIsDualCasting()), 1.0f);
                }
                PayCast(a, RE::ActorValue::kStamina, GetSkillStaminaCost(a, spell), 0.0f);
            }
            func(a_AMC, a_doCast, a_targetCount, a_spell);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct FinishCastingHook {
        static void thunk(RE::ActorMagicCaster* a_AMC) {
            auto a = a_AMC->GetCasterAsActor();
            auto source = a_AMC->GetCastingSource();

            std::vector<RE::SpellItem*> vecSpellsFinish;
            RE::HandleEntryPoint(RE::PerkEntryPoint::kApplyReanimateSpell, a, &vecSpellsFinish, "CastSpell", 14,
                                 {a_AMC->currentSpell, a});
            CastSpellsPerk(vecSpellsFinish, a, a);
            //RE::ConsoleLog::GetSingleton()->Print("FinishCast!");
            func(a_AMC);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };


    struct OnHitHook {
        static void thunk(RE::Actor* a_victim, RE::HitData& hit) {
            const auto attackerPtr = hit.aggressor.get();
            auto* attacker = attackerPtr.get();
            auto* weapon = hit.weapon;

            func(a_victim, hit);
            if (!attacker || !weapon) return;

            if (hit.flags.any(RE::HitData::Flag::kCritical)) {
                CastSpellsWeapon(4, attacker, weapon, a_victim);
                CastSpellsWeapon(5, attacker, weapon, attacker);
            } else if (hit.flags.any(RE::HitData::Flag::kSneakAttack)) {
                CastSpellsWeapon(6, attacker, weapon, a_victim);
                CastSpellsWeapon(7, attacker, weapon, attacker);
            } else {
                CastSpellsWeapon(8, attacker, weapon, attacker);
            }

            if (a_victim->IsDead()) return;
            std::uint8_t whenHit = 25;
            if (hit.flags.any(RE::HitData::Flag::kCritical)) {
                whenHit = 21;
            } else if (hit.flags.any(RE::HitData::Flag::kSneakAttack)) {
                whenHit = 23;
            }
            CastSpellsWeapon(whenHit, a_victim, weapon, attacker);

            std::vector<RE::SpellItem*> onSelf;
            RE::HandleEntryPoint(RE::PerkEntryPoint::kApplyCombatHitSpell, a_victim, &onSelf, "CastSpell",
                                 static_cast<std::uint8_t>(whenHit + 1), {weapon, attacker});
            CastSpellsPerk(onSelf, a_victim, a_victim);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct StartHitting {
        static void thunk(RE::Actor* a_AI) {
            // auto a = a_AMC->GetCasterAsActor();
            // auto source = a_AMC->GetCastingSource();
            //if (a_AI->GetActorRuntimeData().currentProcess) 
            //   if (a_AI->GetActorRuntimeData().currentProcess->high)
            if (GetAttackData(a_AI)) {
                if (a_AI->GetAttackingWeapon()) {
                
                    if (RE::TESBoundObject* objectweapon = a_AI->GetAttackingWeapon()->object) {
                         if (RE::TESObjectWEAP* weap = objectweapon->As<RE::TESObjectWEAP>()) {
                            RE::AttackData A_Data =
                                a_AI->GetActorRuntimeData().currentProcess->high->attackData.get()->data;

                            if (A_Data.flags.any(RE::AttackData::AttackFlag::kPowerAttack) == 1 && a_AI->IsSneaking()) {
                                if (a_AI->GetActorRuntimeData().currentProcess->high->attackData.get()->data.pad34 !=
                                    77) {
                                // RE::ConsoleLog::GetSingleton()->Print("Hello, power!");
                                a_AI->GetActorRuntimeData().currentProcess->high->attackData.get()->data.pad34 = 77;
                                CastSpellsWeapon(9, a_AI, weap, a_AI);
                                } else {
                                a_AI->GetActorRuntimeData().currentProcess->high->attackData.get()->data.pad34 = 74;
                                }
                            } else if (A_Data.flags.any(RE::AttackData::AttackFlag::kPowerAttack) == 1 &&
                                       !a_AI->IsSneaking()) {
                                // RE::ConsoleLog::GetSingleton()->Print("Hello, normalcy!");
                                CastSpellsWeapon(10, a_AI, weap, a_AI);
                            } else {
                                CastSpellsWeapon(11, a_AI, weap, a_AI);
                            }
                    }
                }
            }
            }
            func(a_AI);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    //struct TimeMult {
    //    static void thunk(RE::Character* a_Killed, float timestep) {
    //        // RE::ConsoleLog::GetSingleton()->Print(a_Killed->GetUserData()->GetName());
    //        
    //        if ((rand() % (90 - 47) + 47) == 49) {
    //            char buffer[150];
    //            sprintf_s(buffer, "angles: %f ", a_Killed->GetActorRuntimeData().lastUpdate * 100);
    //            RE::ConsoleLog::GetSingleton()->Print(buffer);
    //            RE::ConsoleLog::GetSingleton()->Print(a_Killed->GetName());
    //        }
    //        //a_Killed->GetActorRuntimeData().lastUpdate *= 10;
    //        // RE::ConsoleLog::GetSingleton()->Print("Hello, playerski!");
    //        timestep = 1.0f;
    //        func(a_Killed, timestep);
    //    }
    //    static inline REL::Relocation<decltype(thunk)> func;
    //};   

    template <int N>
    struct RegenTimeHook {
        static void thunk(RE::Actor* a_actor, float a_delta) {
            func(a_actor, a_delta * GetTimeScale(a_actor, {6}, {RE::ActorValue::kLeftMobilityCondition}));
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };
    using HealthRegenHook = RegenTimeHook<0>;
    using MagickaRegenHook = RegenTimeHook<1>;
    using StaminaRegenHook = RegenTimeHook<2>;
    using VoiceRecoveryHook = RegenTimeHook<3>;
    using ShoutingTimeHook = RegenTimeHook<4>;
    using CombatTimeHook = RegenTimeHook<5>;

    struct StartDying {
        static bool thunk(RE::Character* a_victim, RE::Character* a_killer) {
            const bool dies = func(a_victim, a_killer);
            if (dies && a_killer) {
                CastSpellsTarget(3, a_killer, a_victim);

                std::vector<RE::SpellItem*> onSelf;
                RE::HandleEntryPoint(RE::PerkEntryPoint::kApplyBashingSpell, a_killer, &onSelf, "CastSpell", 12, {a_victim});
                CastSpellsPerk(onSelf, a_killer, a_killer);
            }
            return dies;
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct ReanimatedHook {
        static inline RE::SpellItem* ability = nullptr;

        static void Load() {
            const std::string& text = *Settings::BaseAttackSpeedAbility;
            const auto bar = text.find('|');
            if (bar == std::string::npos) return;
            const auto id = static_cast<RE::FormID>(std::strtoul(text.c_str() + bar + 1, nullptr, 16));
            ability = RE::TESDataHandler::GetSingleton()->LookupForm<RE::SpellItem>(id, text.substr(0, bar));
            if (!ability) SKSE::log::warn("BaseAttackSpeedAbility: {} was not found", text);
        }

        static void thunk(RE::PerkEntryPoint a_entryPoint, RE::Actor* a_reanimator, RE::SpellItem* a_spell,
                          RE::Actor* a_actor, RE::SpellItem** a_perkSpell) {
            func(a_entryPoint, a_reanimator, a_spell, a_actor, a_perkSpell);

            auto* caster = ability && a_actor ? a_actor->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant) : nullptr;
            if (caster) caster->ProcessQuickRelease(ability, a_actor, nullptr, false);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct AnimationSpeed {
        static void thunk(RE::hkbClipGenerator* a_clip, const RE::hkbContext& a_context, float a_timestep) {
            auto* graph = GetActorFromHkbCharacter(a_context.character);
            auto* actor = graph ? graph->holder : nullptr;
            auto* triggers = a_clip->triggers.get();
            const char* project = graph ? graph->projectName.c_str() : nullptr;
            if (!actor || !triggers || !project) return func(a_clip, a_context, a_timestep);

            const bool human = strstr(project, "DefaultMale") || strstr(project, "DefaultFemale") ||
                               strstr(project, "FirstPerson");
            if (human ? !*Settings::MultiHitFix : !*Settings::CreatureWeaponSpeed) {
                return func(a_clip, a_context, a_timestep);
            }

            constexpr auto none = static_cast<std::uint32_t>(RE::hkbEventBase::SystemEventIDs::kNull);
            const auto hitFrame = get_implicit_id_event(a_context.behavior, "HitFrame");
            std::vector<std::int32_t> hits;
            for (std::int32_t i = 0; hitFrame != none && i < triggers->triggers.size(); i++) {
                if (static_cast<std::uint32_t>(triggers->triggers[i].event.id) == hitFrame) hits.push_back(i);
            }
            if (hits.empty()) return func(a_clip, a_context, a_timestep);

            if (human) {
                KeepOneHit(a_clip, triggers, hits, get_implicit_id_event(a_context.behavior, "AttackWinEnd"));
                return func(a_clip, a_context, a_timestep);
            }

            float speed = actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kWeaponSpeedMult);
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModPercentBlocked, actor, &speed, "TimeScale", 3, {});
            if (*Settings::CreatureWeaponSpeedBaseValueZero) speed += 1.0f;
            if (speed <= 0.0f && *Settings::CreatureWeaponSpeedDefaultMessage) {
                static std::atomic<bool> shown = false;
                if (!shown.exchange(true)) {
                    RE::SendHUDMessage::ShowHUDMessage(
                        "A creature's WeaponSpeedMult is 0, consider changing the aTweaks toml settings", nullptr, true);
                }
            }
            speed = std::max(speed, static_cast<float>(*Settings::CreatureWeaponSpeedMinimum));

            const float authored = a_clip->playbackSpeed;
            a_clip->playbackSpeed = authored * speed;
            func(a_clip, a_context, a_timestep);
            a_clip->playbackSpeed = authored;
        }

        static void KeepOneHit(RE::hkbClipGenerator* a_clip, RE::hkbClipTriggerArray* a_triggers,
                               const std::vector<std::int32_t>& a_hits, std::uint32_t a_winEnd) {
            const char* name = a_clip->animationName.c_str();
            if (a_hits.size() < 2 || !name || a_winEnd == static_cast<std::uint32_t>(RE::hkbEventBase::SystemEventIDs::kNull)) return;
            for (const auto* skip : {"SpecialAttackPower", "H2H_Attack", "DW1HM1HM_PowerAttack", "AttackPowerKnifeSlashCombo"}) {
                if (IsCurrentAnimSubString(name, skip)) return;
            }
            static thread_local std::mt19937 rng{std::random_device{}()};
            const auto keep = std::uniform_int_distribution<std::size_t>(0, a_hits.size() - 1)(rng);
            for (std::size_t i = 0; i < a_hits.size(); i++) {
                if (i != keep) {
                    a_triggers->triggers[a_hits[i]].event.id = static_cast<RE::hkbEventBase::SystemEventIDs>(a_winEnd);
                }
            }
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    template <class Tag>
    struct AnimationTimeHook {
        static void thunk(RE::Character* a_actor, RE::BSAnimationUpdateData& a_data) {
            a_data.deltaTime *= GetTimeScale(
                a_actor, {2, 6}, {RE::ActorValue::kLeftMobilityCondition, RE::ActorValue::kRightMobilityCondition});
            func(a_actor, a_data);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct LookTurnHook {
        struct UpdateData {
            RE::MovementHandlerUpdateDataSmallDelta* input;
            RE::MovementHandlerOutputDataSmallDelta* output;
        };
        static inline thread_local float scale = 1.0f;

        static void thunk(void* a_agent, UpdateData* a_data) {
            func(a_agent, a_data);
            if (scale > 0.0f) a_data->output->angularVelocity.z /= scale;
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct ModifyMovement {
        static void thunk(RE::Actor* a_actor, float a_delta) {
            const float scale = GetTimeScale(a_actor, {2, 6}, {RE::ActorValue::kLeftMobilityCondition,
                                                               RE::ActorValue::kRightMobilityCondition});
            const float previous = std::exchange(LookTurnHook::scale, a_actor->IsPlayerRef() ? scale : 1.0f);
            func(a_actor, a_delta * scale);
            LookTurnHook::scale = previous;
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    template <class Tag>
    struct ProjectileTimeHook {
        static void thunk(RE::Projectile* a_projectile, float a_delta) {
            auto* cause = a_projectile->GetActorCause();
            const auto shooter = cause ? cause->actor.get() : RE::NiPointer<RE::Actor>{};
            if (shooter) {
                const std::uint8_t channel = shooter->IsPlayerRef() ? 5 : 4;
                a_delta *= GetTimeScale(shooter.get(), {channel}, {RE::ActorValue::kLeftAttackCondition});
            }
            func(a_projectile, a_delta);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    struct ModifyMovementActor {
        static RE::bhkCharacterController* thunk(RE::Actor* a_thismmpc, float a_arg2, const RE::NiPoint3& a_positionMMPC) {
            //float MovementAngle = a_this->AsActorValueOwner()->GetActorValue(LookupActorValueByName("RightAttackCondition"));
            float MovementAngle = Serialization::GetMovementAngle();

            auto Delta = a_positionMMPC;
            // if (*Settings::WhirlwindSprint) {
            //     RE::ConsoleLog::GetSingleton()->Print("buffer");
            // }

            if (*Settings::WhirlwindSprint == true && a_thismmpc == RE::PlayerCharacter::GetSingleton()) {
                //bool IsDashing = IsAnimPlaying(a_this, std::string("ForwardRoll"));
            bool IsDashing = IsAnimPlaying(a_thismmpc, std::string("Whirlwind"));

                Delta.z = 0.0f;
                float distance = Delta.Length();
                RE::HandleEntryPoint(RE::PerkEntryPoint::kModPercentBlocked, a_thismmpc, &distance, "WhirlwindDash", 2,
                                     {});
                //distance *=
                //    a_this->AsActorValueOwner()->GetActorValue(RE::ActorValue::kLeftAttackCondition) / 100.0f;
                double angleOfmovement = std::atan2(Delta.y, Delta.x) * 180 / (atan(1) * 4);
                if (IsDashing) {
                                double newangle = double(MovementAngle);
                                float newY = std::sin(float(newangle) * atan(1) * 4 / 180) * distance;
                                float newX = std::cos(float(newangle) * atan(1) * 4 / 180) * distance;
                                 //char buffer[150];
                                 //sprintf_s(buffer, "angles: %f, %f, %f, %f, %f", Delta.y, Delta.x, newangle, newY,
                                 //newX); RE::ConsoleLog::GetSingleton()->Print(buffer);
                                Delta.x = newX;
                                Delta.y = newY;
                } else if (distance > 0.5f) {
                                Serialization::SetMovementAngle(angleOfmovement);
                                //a_this->AsActorValueOwner()->SetActorValue((LookupActorValueByName("RightAttackCondition")),
                                //                                           (angleOfmovement));

                                // char buffer[150];

                                // sprintf_s(buffer, "angle2s: %f, %f, %f, %f", Delta.y, Delta.x, angleOfmovement,
                                //           a_this->AsActorValueOwner()->GetActorValue(LookupActorValueByName("MovementAngle")));
                                // RE::ConsoleLog::GetSingleton()->Print(buffer);
                }
                Delta.z = a_positionMMPC.z;
            }
            if (*Settings::MovementSpeedFix == true &&
                a_thismmpc->AsActorValueOwner()->GetActorValue(RE::ActorValue::kSpeedMult) < 1.0f) {
                Delta.x *= 0.01f;
                Delta.y *= 0.01f;
                //&&(a_thismmpc->AsActorState()->GetAttackState() == (RE::ATTACK_STATE_ENUM::kSwing) ||
                //   a_thismmpc->AsActorState()->GetAttackState() == RE::ATTACK_STATE_ENUM::kHit ||
                //   a_thismmpc->AsActorState()->GetAttackState() == RE::ATTACK_STATE_ENUM::kFollowThrough ||
                //   a_thismmpc->AsActorState()->GetAttackState() == RE::ATTACK_STATE_ENUM::kNextAttack)
            }
            if (*Settings::PowerAttackingForcedMovement != 100.0f) {
                auto* attack = GetAttackData(a_thismmpc);
                if (attack && attack->data.flags.any(RE::AttackData::AttackFlag::kPowerAttack)) {
                    Delta.x *= *Settings::PowerAttackingForcedMovement / 100.0f;
                    Delta.y *= *Settings::PowerAttackingForcedMovement / 100.0f;
                }
            }
            return func(a_thismmpc, a_arg2, Delta);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

        struct ModifyMovementActorNPC {
        static RE::bhkCharacterController* thunk(RE::Actor* a_NPCmma, float a_arg2a, const RE::NiPoint3& a_positionMMA) {
            auto Delta = a_positionMMA;
            if (*Settings::MovementSpeedFix == true &&
                a_NPCmma->AsActorValueOwner()->GetActorValue(RE::ActorValue::kSpeedMult) < 1.0f) {
                Delta.x *= 0.01f;
                Delta.y *= 0.01f;
            }
            return func(a_NPCmma, a_arg2a, Delta);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    static void ApplyPerkRegen(RE::Actor* a_actor, float a_delta) {
        if (!a_actor->HasPerkEntries(RE::PerkEntryPoint::kModPercentBlocked)) return;
        constexpr std::pair<std::uint8_t, RE::ActorValue> regens[]{
            {8, RE::ActorValue::kHealth}, {9, RE::ActorValue::kStamina}, {10, RE::ActorValue::kMagicka}};
        const float scale = GetTimeScale(a_actor, {6}, {RE::ActorValue::kLeftMobilityCondition});
        for (const auto& [channel, value] : regens) {
            float regen = 0.0f;
            RE::HandleEntryPoint(RE::PerkEntryPoint::kModPercentBlocked, a_actor, &regen, "TimeScale", channel, {});
            if (regen > 0.0f) {
                a_actor->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, value,
                                                            regen * a_delta * scale);
            }
        }
    }

    static void ApplyStaminaDebuffs(RE::Actor* a_actor) {
        using AV = RE::ActorValue;
        using Mod = RE::ACTOR_VALUE_MODIFIER;
        auto* values = a_actor->AsActorValueOwner();
        const float start = static_cast<float>(*Settings::ProgressiveStaminaDebuffStartValue);
        const float maxStamina = values->GetBaseActorValue(AV::kStamina) +
                                 a_actor->GetActorValueModifier(Mod::kPermanent, AV::kStamina) +
                                 a_actor->GetActorValueModifier(Mod::kTemporary, AV::kStamina);
        const float previous = values->GetActorValue(AV::kRightAttackCondition);
        if (start <= 0.0f || maxStamina <= 0.0f || !std::isfinite(previous)) return;

        const float current = 100.0f * values->GetActorValue(AV::kStamina) / maxStamina;
        if (std::abs(current - previous) < 0.01f) return;

        const auto change = [&](const auto& a_min, const auto& a_max, std::initializer_list<AV> a_values) {
            const auto debuff = [&](float a_percent) {
                const float amount = std::max(start - a_percent, 0.0f) / start;
                return amount > 0.0f ? static_cast<float>(*a_min + (*a_max - *a_min) * amount) : 0.0f;
            };
            const float delta = debuff(current) - debuff(previous);
            if (delta == 0.0f) return;
            for (const auto value : a_values) values->ModActorValue(Mod::kPermanent, value, -delta);
        };
        change(Settings::ScalingMovementSpeedMinValue, Settings::ScalingMovementSpeedMaxValue, {AV::kSpeedMult});
        change(Settings::ScalingSpellCostMinValue, Settings::ScalingSpellCostMaxValue,
               {AV::kIllusionModifier, AV::kDestructionModifier, AV::kConjurationModifier, AV::kRestorationModifier,
                AV::kAlterationModifier});
        change(Settings::ScalingStaminaRegenMinValue, Settings::ScalingStaminaRegenMaxValue, {AV::kStaminaRateMult});
        change(Settings::ScalingAttackDamageMinValue, Settings::ScalingAttackDamageMaxValue, {AV::kAttackDamageMult});
        change(Settings::ScalingAttackSpeedMinValue, Settings::ScalingAttackSpeedMaxValue,
               {AV::kWeaponSpeedMult, AV::kLeftWeaponSpeedMultiply});
        values->ModActorValue(Mod::kPermanent, AV::kRightAttackCondition, current - previous);
    }

    template <class T>
    struct ActorUpdateHook {
        static void thunk(T* a_actor, float a_delta) {
            if (*Settings::ProgressiveStaminaDebuffs) ApplyStaminaDebuffs(a_actor);
            ApplyPerkRegen(a_actor, a_delta);
            func(a_actor, a_delta);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };
        struct GetMaxActorValueAE {
            static auto Call(RE::ActorValueOwner* a_AVOm, RE::ActorValue indexs) -> float {
            float maxAV = (a_AVOm->GetPermanentActorValue(indexs));
            RE::Actor* a_actor = SKSE::stl::adjust_pointer<RE::Actor>(a_AVOm, -0x0B8);
            if (a_actor) {
                maxAV = a_AVOm->GetBaseActorValue(indexs) +
                        a_actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kPermanent, indexs) +
                        a_actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, indexs);
            }
            return maxAV;
            }
        };

                struct GetMaxActorValueHMSE {
            static float Call(RE::ActorValueOwner* a_AVO, RE::ActorValue index) {
            float maxAV = (a_AVO->GetPermanentActorValue(index));
            RE::Actor* a_actor = SKSE::stl::adjust_pointer<RE::Actor>(a_AVO, -0x0B0);
            if (a_actor) {
                maxAV = a_AVO->GetBaseActorValue(index) +
                        a_actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kPermanent, index) +
                        a_actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, index);
            }
            return maxAV;
            }
        };

                struct GetMaxActorValueStamSE {
            static float Call(RE::ActorValueOwner* a_AVOc) {
            float maxAV = (a_AVOc->GetPermanentActorValue(RE::ActorValue::kStamina));

                RE::Actor* a_actor = SKSE::stl::adjust_pointer<RE::Actor>(a_AVOc, -0x0B0);
                maxAV = a_AVOc->GetBaseActorValue(RE::ActorValue::kStamina) +
                        a_actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kStamina) +
                        a_actor->GetActorValueModifier(RE::ACTOR_VALUE_MODIFIER::kTemporary, RE::ActorValue::kStamina);
            return maxAV;
            }
        };


    struct arrowImpactHook {
        static void thunk(RE::ArrowProjectile* a_AP, RE::TESObjectREFR* a_Target, void* a_arg3, float effective_toggle,
                          float arg_unk) {
            auto* cause = a_AP->GetActorCause();
            if (cause && cause->actor.get() && *Settings::BowEnchantFix) effective_toggle = -1.0f;
            func(a_AP, a_Target, a_arg3, effective_toggle, arg_unk);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };
        struct EnchantScaleHook {
            struct Hit {
                const RE::MagicItem* enchant = nullptr;
                float scale = 1.0f;
            };
            static inline thread_local Hit current{};

            static void thunk(RE::ActorMagicCaster* a_caster, RE::ActiveEffect* a_effect, float a_power,
                              bool a_hostileOnly) {
                auto* mgef = current.enchant && a_effect && a_effect->spell == current.enchant
                                 ? a_effect->GetBaseObject()
                                 : nullptr;

                if (mgef && !mgef->ContainsKeywordString("NoPAenchantScale")) {
                    const bool duration = mgef->HasKeywordString("PAEnchantScaleDuration");
                    const bool magnitude = mgef->HasKeywordString("PAEnchantScaleMagnitude");

                    if (duration) a_effect->duration *= current.scale;
                    if (magnitude) a_effect->magnitude *= current.scale;
                    if (!duration && !magnitude) a_power *= current.scale;
                }
                func(a_caster, a_effect, a_power, a_hostileOnly);
            }
            static inline REL::Relocation<decltype(thunk)> func;
        };

        struct MeleeEnchantHook {
            static float Perks(RE::Actor* a_actor, RE::MagicItem* a_enchant, std::uint8_t a_channel, double a_start) {
                float value = static_cast<float>(a_start);
                RE::HandleEntryPoint(RE::PerkEntryPoint::kModSpellCost, a_actor, &value, "Enchant", a_channel, {a_enchant});
                return value;
            }

            static bool CanScale(RE::Actor* a_actor, RE::MagicItem* a_enchant) {
                auto* attack = GetAttackData(a_actor);
                return *Settings::PowerAttackEnchant && attack &&
                       attack->data.flags.any(RE::AttackData::AttackFlag::kPowerAttack) &&
                       (*Settings::PowerAttackEnchantNPCs || a_actor->IsPlayerRef()) &&
                       (!*Settings::PowerAttackEnchantRequiresPerk || Perks(a_actor, a_enchant, 6, 0.0) >= 1.0f);
            }

            static void thunk(RE::MagicCaster* a_MC, RE::MagicItem* a_MI, RE::Actor* a_target, void* boundobject,
                              bool arg_bool) {
                auto* actor = a_MC->GetCasterAsActor();
                auto* values = actor ? actor->AsActorValueOwner() : nullptr;
                const auto pool = RE::MagicUtilities::GetAssociatedResource(a_MI, a_MC->GetCastingSource());
                const float charge = values && pool != RE::ActorValue::kNone ? values->GetActorValue(pool) : 0.0f;
                float scale = 1.0f;
                float extraCharge = 0.0f;

                if (CanScale(actor, a_MI)) {
                    const float normal = a_MI->CalculateMagickaCost(actor);
                    const float extra = normal * std::max(Perks(actor, a_MI, 7, *Settings::PowerAttackEnchantExtraCost), 0.0f);
                    const float share = std::clamp(Perks(actor, a_MI, 8, *Settings::PowerAttackEnchantMagickaShare), 0.0f, 1.0f);
                    const float magicka = Perks(actor, a_MI, 5, 0.0) + extra * share;
                    extraCharge = pool != RE::ActorValue::kNone ? extra * (1.0f - share) : 0.0f;

                    const bool canPay = (magicka <= 0.0f || values->GetActorValue(RE::ActorValue::kMagicka) > magicka) &&
                                        (extraCharge <= 0.0f || charge >= normal + extraCharge);
                    if (canPay) {
                        scale = Perks(actor, a_MI, 4, *Settings::PowerAttackEnchantBaseMag);
                        if (magicka > 0.0f) {
                            values->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, RE::ActorValue::kMagicka, -magicka);
                        }
                    } else {
                        extraCharge = 0.0f;
                    }
                }

                const auto previous = std::exchange(EnchantScaleHook::current, {a_MI, scale});
                func(a_MC, a_MI, a_target, boundobject, arg_bool);
                EnchantScaleHook::current = previous;

                if (extraCharge > 0.0f && values->GetActorValue(pool) < charge) {
                    values->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, pool, -extraCharge);
                }
            }
            static inline REL::Relocation<decltype(thunk)> func;
        };

    struct ItemCardHook {
        static void thunk(RE::ItemCard* a_card, RE::TESForm* a_form) {
            func(a_card, a_form);

            auto* player = RE::PlayerCharacter::GetSingleton();
            auto* spell = a_form ? a_form->As<RE::SpellItem>() : nullptr;
            if (!spell || !player || !*Settings::ShowCostsInMagicMenu) return;
            const auto type = spell->GetSpellType();
            if (type != RE::MagicSystem::SpellType::kSpell && type != RE::MagicSystem::SpellType::kPower &&
                type != RE::MagicSystem::SpellType::kLesserPower) return;

            const char* description = a_card->infoText.c_str();
            std::string text = description ? description : "";
            const auto length = text.size();
            const auto add = [&](std::string_view a_name, float a_cost, std::string_view a_unit) {
                if (a_cost < 0.5f) return;
                if (!text.empty()) text += '\n';
                text += std::format("{} cost: {:.0f}{}", a_name, a_cost, a_unit);
            };

            const bool stream = spell->GetCastingType() == RE::MagicSystem::CastingType::kConcentration;
            const float stamina = GetCastStaminaCost(player, spell, false);
            const float skill = GetSkillStaminaCost(player, spell);
            if (stream) {
                add("Stamina", skill, " to start");
                add("Stamina", stamina, " per second");
            } else {
                add("Stamina", stamina + skill, "");
            }
            add("Health", GetCastHealthCost(player, spell, false), stream ? " per second" : "");
            if (text.size() == length) return;

            RE::GFxValue value;
            value.SetString(text.c_str());
            a_card->obj.SetMember("effects", value);
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    static void Install() {
        stl::write_vfunc<RE::PlayerCharacter, 0xAD, ActorUpdateHook<RE::PlayerCharacter>, 0>();
        stl::write_vfunc<RE::Character, 0xAD, ActorUpdateHook<RE::Character>, 0>();

        stl::write_vfunc<RE::ActorMagicCaster, 0x1D, Update, 0>();
        stl::write_vfunc<RE::ActorMagicCaster, 0x16, DualCasting, 0>();
        stl::write_vfunc<RE::ActorMagicCaster, 0x1C, EnchantScaleHook, 0>();

       stl::write_vfunc<RE::ActorMagicCaster, 0x04, StartChargingHook, 0>();
       stl::write_vfunc<RE::ActorMagicCaster, 0x05, FinishChargingHook, 0>();
       stl::write_vfunc<RE::ActorMagicCaster, 0x06, StartCastingHook, 0>();
       stl::write_vfunc<RE::ActorMagicCaster, 0x09, SpellCastHook, 0>();
       stl::write_vfunc<RE::ActorMagicCaster, 0x07, FinishCastingHook, 0>();        
       // 
       // 
       //// 
        stl::write_vfunc<RE::PlayerCharacter, 0x0EF, StartHitting, 0>();
        stl::write_vfunc<RE::PlayerCharacter, 0x0C8, ModifyMovementActor, 0>();
        stl::write_vfunc<RE::MovementHandlerAgentPlayerControls, 0x02, LookTurnHook, 1>();
        stl::write_vfunc<RE::Character, 0x0C8, ModifyMovementActorNPC, 0>();


       // //stl::write_vfunc<RE::PlayerCharacter, 0x1, StartApplying, 4>();
       // //stl::write_vfunc<RE::Character, 0x1, StartApplying, 4>();
       stl::write_vfunc<RE::PlayerCharacter, 0x79, AnimationTimeHook<RE::PlayerCharacter>, 0>();
       stl::write_vfunc<RE::Character, 0x79, AnimationTimeHook<RE::Character>, 0>();
       stl::write_vfunc<RE::hkbClipGenerator, 0x05, AnimationSpeed, 0>();

        // stl::write_vfunc<RE::Projectile, 0xAB, ProjectileUpdateHook>();
        stl::write_vfunc<RE::ConeProjectile, 0xAB, ProjectileTimeHook<RE::ConeProjectile>>();
        stl::write_vfunc<RE::MissileProjectile, 0xAB, ProjectileTimeHook<RE::MissileProjectile>>();
        stl::write_vfunc<RE::ArrowProjectile, 0xAB, ProjectileTimeHook<RE::ArrowProjectile>>();

        stl::write_vfunc<RE::BeamProjectile, 0xAB, ProjectileTimeHook<RE::BeamProjectile>>();
        stl::write_vfunc<RE::FlameProjectile, 0xAB, ProjectileTimeHook<RE::FlameProjectile>>();



        REL::Relocation<std::uintptr_t> HealthRegenHookAddress{RELOCATION_ID(37831, 38785),
                                                               REL::Relocate(0x183, 0x196)};
        stl::write_thunk_call<HealthRegenHook>(HealthRegenHookAddress.address());

        REL::Relocation<std::uintptr_t> StaminaRegenHookAddress{RELOCATION_ID(37831, 38785),
                                                                REL::Relocate(0x18E, 0x1A1)};
        stl::write_thunk_call<StaminaRegenHook>(StaminaRegenHookAddress.address());

        REL::Relocation<std::uintptr_t> MagickaRegenHookAddress{RELOCATION_ID(37831, 38785),
                                                                REL::Relocate(0x1A5, 0x208)};
        stl::write_thunk_call<MagickaRegenHook>(MagickaRegenHookAddress.address());

        REL::Relocation<std::uintptr_t> VoiceRecoveryHookAddress{RELOCATION_ID(37831, 38785),
                                                                 REL::Relocate(0x1C7, 0x229)};
        stl::write_thunk_call<VoiceRecoveryHook>(VoiceRecoveryHookAddress.address());

        REL::Relocation<std::uintptr_t> ShoutingTimeHookAddress{RELOCATION_ID(37831, 38785),
                                                                REL::Relocate(0x123, 0x12D)};
        stl::write_thunk_call<ShoutingTimeHook>(ShoutingTimeHookAddress.address());

        REL::Relocation<std::uintptr_t> CombatTimeHookAddress{RELOCATION_ID(37831, 38785), REL::Relocate(0xEA, 0xF4)};
        stl::write_thunk_call<CombatTimeHook>(CombatTimeHookAddress.address());


        
        //if SKYRIM_REL_CONSTEXPR (REL::Module::IsAE()) {
        //    REL::Relocation<std::uintptr_t> DualCastSpellCheck{RELOCATION_ID(0, 38765), REL::Relocate(0x0, 0x8D)};
        //    REL::safe_fill(DualCastSpellCheck.address(), REL::NOP, 0x9);

        //} else {
        //    REL::Relocation<std::uintptr_t> DualCastSpellCheck{RELOCATION_ID(0, 0), REL::Relocate(0x0, 0x0)};
        //    REL::safe_fill(DualCastSpellCheck.address(), REL::NOP, 0x9);
        //}

        //REL::Relocation<std::uintptr_t> MagickaRegenHookAddress{RELOCATION_ID(37831, 0),
        //                                                        REL::Relocate(0x196, 0)};
        //stl::write_thunk_call<MagickaRegenHook>(MagickaRegenHookAddress.address());





        if (REL::Module::IsAE() && REL::Module::get().version() < SKSE::RUNTIME_SSE_1_6_629) {
            SKSE::log::warn("The max health, magicka and stamina patch needs game version 1.6.629 or newer");
        } else if (REL::Module::IsAE()) {
            REL::Relocation<std::uintptr_t> targetHMSAE{RELOCATION_ID(0, 38460), REL::Relocate(0x0, 0x1A1)};

            // lea rcx, [rdi+0xB8]
            stl::safe_write(targetHMSAE.address() + 0x00,
                            std::array<std::uint8_t, 7>{0x48, 0x8D, 0x8F, 0xB8, 0x00, 0x00, 0x00});

            // mov edx, r15d
            stl::safe_write(targetHMSAE.address() + 0x07, std::array<std::uint8_t, 3>{0x41, 0x8B, 0xD7});

            // (float)(RE::ActorValueOwner*, RE::ActorValue)
            stl::write_call<GetMaxActorValueAE>(targetHMSAE.address() + 0x0A);

            // NOP
            stl::safe_write(targetHMSAE.address() + 0x0F, std::array<std::uint8_t, 5>{0x90, 0x90, 0x90, 0x90, 0x90});
        } else {
            REL::Relocation<std::uintptr_t> targetHMSE{RELOCATION_ID(37515, 0), REL::Relocate(0x1A6, 0)};

            // mov edx, r15d
            stl::safe_write(targetHMSE.address() + 0x00, std::array<std::uint8_t, 3>{0x41, 0x8B, 0xD7});

            // mov rcx, [r14]
            stl::safe_write(targetHMSE.address() + 0x03, std::array<std::uint8_t, 3>{0x4C, 0x89, 0xF1});

            // (float)(RE::ActorValueOwner*, RE::ActorValue)
            stl::write_call<GetMaxActorValueHMSE>(targetHMSE.address() + 0x06);

            // NOP
            stl::safe_write(targetHMSE.address() + 0x0B, std::array<std::uint8_t, 1>{0x90});

            REL::Relocation<std::uintptr_t> targetStaminaSE{RELOCATION_ID(37510, 0), REL::Relocate(0xE6, 0)};

            // mov rcx, rdi
            stl::safe_write(targetStaminaSE.address() + 0x00, std::array<std::uint8_t, 3>{0x48, 0x89, 0xF9});

            // (float)(RE::ActorValueOwner*)
            stl::write_call<GetMaxActorValueStamSE>(targetStaminaSE.address() + 0x03);

            // NOP
            stl::safe_write(targetStaminaSE.address() + 0x08,
                            std::array<std::uint8_t, 6>{0x90, 0x90, 0x90, 0x90, 0x90, 0x90});
        }

        REL::Relocation<std::uintptr_t> FunctionModifyMovement{RELOCATION_ID(36359, 37350), REL::Relocate(0xF0, 0xFB)};
        stl::write_thunk_call<ModifyMovement>(FunctionModifyMovement.address());

        REL::Relocation<std::uintptr_t> functionA{RELOCATION_ID(37673, 38627), REL::Relocate(0x3C0, 0x4A8)};
        stl::write_thunk_call<OnHitHook>(functionA.address());

        REL::Relocation<std::uintptr_t> functionC{RELOCATION_ID(36872, 37896), REL::Relocate(0x588, 0x5F8)};
        stl::write_thunk_call<StartDying>(functionC.address());

         REL::Relocation<std::uintptr_t> arrowImpact{RELOCATION_ID(42547, 43710), REL::Relocate(0x1CE, 0x241)};
        stl::write_thunk_call<arrowImpactHook>(arrowImpact.address());

         REL::Relocation<std::uintptr_t> meleeImpact{RELOCATION_ID(37799, 38748), REL::Relocate(0x138, 0x13B)};
        stl::write_thunk_call<MeleeEnchantHook>(meleeImpact.address());

        REL::Relocation<std::uintptr_t> reanimated{RELOCATION_ID(37865, 38820), 0xBA};
        stl::write_thunk_call<ReanimatedHook>(reanimated.address());

        REL::Relocation<std::uintptr_t> itemCard{RELOCATION_ID(51152, 52032), 0x8F};
        stl::write_thunk_call<ItemCardHook>(itemCard.address());


    }
};

//void CastSpellMult(RE::StaticFunctionTag*, RE::Actor* akSource, RE::SpellItem* akSpell,
//                     RE::Actor* akTarget, float a_effectiveness) {
//    akSource->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
//        ->CastSpellImmediate(akSpell, false, akTarget, a_effectiveness, false, 0.0f, nullptr);
//}
//
//void CastEnchantmentMult(RE::StaticFunctionTag*, RE::Actor* akSource, RE::EnchantmentItem* akEnchantment,
//                         RE::Actor* akTarget, float a_effectiveness) {
//    akSource->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
//        ->CastSpellImmediate(akEnchantment, false, akTarget, a_effectiveness, false, 0.0f, nullptr);
//}
//
//void CastPotionMult(RE::StaticFunctionTag*, RE::Actor* akSource, RE::AlchemyItem* akPotion, RE::Actor* akTarget, float a_effectiveness) {
//    akSource->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
//        ->CastSpellImmediate(akPotion, false, akTarget, a_effectiveness, false, 0.0f, nullptr);
//}
//
//
//void CastIngredientMult(RE::StaticFunctionTag*, RE::Actor* akSource, RE::IngredientItem* akIngredient,
//                    RE::Actor* akTarget, float a_effectiveness) {
//    akSource->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)
//        ->CastSpellImmediate(akIngredient, false, akTarget, a_effectiveness, false, 0.0f, nullptr);
//}

static void CastFromScript(RE::Actor* a_source, RE::MagicItem* a_magic, RE::TESObjectREFR* a_target,
                           float a_effectiveness, float a_override) {
    auto* caster = a_source ? a_source->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant) : nullptr;
    if (!caster || !a_magic) {
        SKSE::log::warn("A script tried to cast with no caster or no magic item");
        return;
    }
    caster->CastSpellImmediate(a_magic, false, a_target, a_effectiveness, false, a_override, a_source);
}

void CastSpellItemMult(RE::StaticFunctionTag*, RE::Actor* akSource, RE::SpellItem* akSpell,
                           RE::EnchantmentItem* akEnchantment,
                           RE::AlchemyItem* akPotion,
                           RE::IngredientItem* akIngredient,
                       RE::TESObjectREFR* akTarget, float a_effectiveness, float a_override) {
    RE::MagicItem* akMagic = nullptr;
    if (akSpell) {
       akMagic = akSpell;
    } else if (akEnchantment) {
       akMagic = akEnchantment;
    } else if (akPotion) {
       akMagic = akPotion;
    } else if (akIngredient) {
       akMagic = akIngredient;
    }
    CastFromScript(akSource, akMagic, akTarget, a_effectiveness, a_override);
}

void CastSpellMult(RE::StaticFunctionTag*, RE::Actor* akSource, RE::TESForm* MagicItem, RE::TESObjectREFR* akTarget,
                   float a_effectiveness, float a_override) {
    CastFromScript(akSource, MagicItem ? MagicItem->As<RE::MagicItem>() : nullptr, akTarget, a_effectiveness, a_override);
}
bool GetEffectWasDualCast(RE::StaticFunctionTag*, RE::ActiveEffect* a_activeEffect) {
    if (a_activeEffect) {
        if (a_activeEffect->flags.any(RE::ActiveEffect::Flag::kDual) == true) {
            return true;
        }
            return false;
    } else {
        return false;
    }
}

bool GetEnchantCostOverrideFlag(RE::StaticFunctionTag*, RE::EnchantmentItem* a_enchant) {
    if (a_enchant) {
        if (a_enchant->data.flags.any(RE::EnchantmentItem::EnchantmentFlag::kCostOverride) == true) {
            return true;
        }
        return false;
    } else {
        return false;
    }
}

void SetEnchantCostOverrideFlag(RE::StaticFunctionTag*, RE::EnchantmentItem* a_enchant, bool set) {
    if (a_enchant) {
        if (set == 1) {
            (a_enchant->data.flags.set(RE::EnchantmentItem::EnchantmentFlag::kCostOverride));

        } else if (set == 0) {
            (a_enchant->data.flags.reset(RE::EnchantmentItem::EnchantmentFlag::kCostOverride));
        }
    }
}

int GetEnchantCostOverrideValue(RE::StaticFunctionTag*, RE::EnchantmentItem* a_enchant) {
    if (a_enchant) {
        return a_enchant->data.costOverride;
    } else {
        return 11111;
    }
}

int GetEnchantChargeOverrideValue(RE::StaticFunctionTag*, RE::EnchantmentItem* a_enchant) {
    if (a_enchant) {
        return a_enchant->data.chargeOverride;
    } else {
        return 11111;
    }
}

void setEnchantCostOverrideValue(RE::StaticFunctionTag*, RE::EnchantmentItem* a_enchant, int CostOverride) {
    if (a_enchant) {
        a_enchant->data.costOverride = CostOverride;
    }
}

void setEnchantChargeOverrideValue(RE::StaticFunctionTag*, RE::EnchantmentItem* a_enchant, int ChargeOverride) {
    if (a_enchant) {  
    a_enchant->data.chargeOverride = ChargeOverride;
    }
}

void AdjustActiveEffectMagnitude(RE::StaticFunctionTag*, RE::ActiveEffect* a_activeEffect, float a_power) {
    if (a_activeEffect) {
        float magnitude = a_activeEffect->magnitude;
        a_activeEffect->magnitude = magnitude * a_power;
    }
}


void AdjustActiveEffectDuration(RE::StaticFunctionTag*, RE::ActiveEffect* a_activeEffect, float a_duration) {
    if (a_activeEffect) {
        const float left = a_activeEffect->duration - a_activeEffect->elapsedSeconds;
        a_activeEffect->duration = a_activeEffect->elapsedSeconds + left * a_duration;
    }
}


bool PapyrusFunctions(RE::BSScript::IVirtualMachine* vm) {
    vm->RegisterFunction("CastSpellItemMult", "ASR_PapyrusFunctions", CastSpellItemMult);
    vm->RegisterFunction("CastSpellMult", "ASR_PapyrusFunctions", CastSpellMult);
    vm->RegisterFunction("GetEffectWasDualCast", "ASR_PapyrusFunctions", GetEffectWasDualCast);
    vm->RegisterFunction("AdjustActiveEffectMagnitude", "ASR_PapyrusFunctions", AdjustActiveEffectMagnitude);
    vm->RegisterFunction("AdjustActiveEffectDuration", "ASR_PapyrusFunctions", AdjustActiveEffectDuration);
    vm->RegisterFunction("GetEnchantCostOverrideFlag", "ASR_PapyrusFunctions", GetEnchantCostOverrideFlag);
    vm->RegisterFunction("SetEnchantCostOverrideFlag", "ASR_PapyrusFunctions", SetEnchantCostOverrideFlag);
    vm->RegisterFunction("GetEnchantCostOverrideValue", "ASR_PapyrusFunctions", GetEnchantCostOverrideValue);
    vm->RegisterFunction("GetEnchantChargeOverrideValue", "ASR_PapyrusFunctions", GetEnchantChargeOverrideValue);
    vm->RegisterFunction("setEnchantCostOverrideValue", "ASR_PapyrusFunctions", setEnchantCostOverrideValue);
    vm->RegisterFunction("setEnchantChargeOverrideValue", "ASR_PapyrusFunctions", setEnchantChargeOverrideValue);
    return true;
}



SKSEPluginLoad(const SKSE::LoadInterface *skse) {
    SKSE::Init(skse, { .trampoline = true, .trampolineSize = 256 });
    SKSE::GetMessagingInterface()->RegisterListener([](SKSE::MessagingInterface::Message *message) {
        if (message->type == SKSE::MessagingInterface::kDataLoaded) {
        
        if (Settings::load_config("Data/SKSE/Plugins/aTweaks.toml"s)) {
                RE::ConsoleLog::GetSingleton()->Print("Atweaks Settings Loaded");
        } else {
                RE::ConsoleLog::GetSingleton()->Print("Atweaks Settings not found");

        }

        //    Serialization::GetSingleton()->SetGlobalValue(1, LookupActorValueByName("Health"));
            Hooks::ReanimatedHook::Load();
            Hooks::Install();

        //RE::ConsoleLog::GetSingleton()->Print("Hello, worldssss!");
   }
        });
    SKSE::GetPapyrusInterface()->Register(PapyrusFunctions);
    //(Settings::load_config("Data/SKSE/Plugins/Asrak.toml"s));
    return true;
}
//
//
//
//                    if (IsCurrentAnimSubString(a_Killed->animationName.c_str(), "Stagger")) {
//    // RE::ConsoleLog::GetSingleton()->Print(a_Killed->animationName.c_str());
//    // a_Killed->playbackSpeed *= 0.98;
//    // a_Killed->playbackSpeed = std::max(a_Killed->playbackSpeed, 0.03f);
//    // a_Killed->time += *g_deltaTime;
//
//    //   a_Killed->binding->animation.get()->duration
//
//    if (a_Killed->time > 1.0f) a_Killed->playbackSpeed += -0.05f;
//    // if (a_Killed->time  1.0f) a_Killed->playbackSpeed = 0.05f;
//
//    // a_actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kRightMobilityCondition) / 10000.0f;
//    // a_timesteps *= 2.0f;
//
//    // a_Killed->playbackSpeed = std::min(a_Killed->playbackSpeed, 1.0f);
//    char buffer[150];
//    sprintf_s(buffer, "angles: %f %f %f %f %f %i", a_Killed->playbackSpeed, a_Killed->localTime, a_Killed->time,
//              a_Killed->binding->animation.get()->duration, a_timesteps, a_Killed->atEnd);
//    RE::ConsoleLog::GetSingleton()->Print(buffer);
//
//    // a_timesteps *= a_actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kRightMobilityCondition) / 100.0f;
//    // a_actor->GetActorRuntimeData().currentProcess->middleHigh->unk2DC = 3.0f;
//}
//if (IsAnimPlaying(a_actor, "Stagger")) RE::ConsoleLog::GetSingleton()->Print(a_Killed->animationName.c_str());


//   struct StartApplying {
//    static bool thunk(RE::MagicTarget* a_MT, RE::MagicTarget::AddTargetData& ATD) {
//        // auto a = a_AMC->GetCasterAsActor();
//        // auto source = a_AMC->GetCastingSource();
//        RE::ConsoleLog::GetSingleton()->Print("Hello, scritter!");
//        RE::Effect* firsteffect = ATD.magicItem->effects[0];
//        if (ATD.effect == firsteffect) {
//            if (ATD.magicItem->GetFullName()) RE::ConsoleLog::GetSingleton()->Print((ATD.magicItem->GetFullName()));
//        }
//        return func(a_MT, ATD);
//    }
//    static inline REL::Relocation<decltype(thunk)> func;
//};
//struct StartApplyinge {
//    static void thunk(RE::BSTEventSource<RE::TESHitEvent>& a_source, RE::TESHitEvent& a_event) {
//        // auto a = a_AMC->GetCasterAsActor();
//        // auto source = a_AMC->GetCastingSource();
//        const auto aggressor = a_event.cause.get();
//        const auto target = a_event.target.get();
//        const auto source = RE::TESForm::LookupByID(a_event.source);
//        const auto projectile = RE::TESForm::LookupByID<RE::BGSProjectile>(a_event.projectile);
//
//        if (aggressor && target && source && projectile) {
//            const auto aggressorActor = aggressor->As<RE::Actor>();
//            const auto targetActor = target->As<RE::Actor>();
//
//            auto spell = source->As<RE::MagicItem>();
//            if (!spell) {
//                if (const auto weapon = source->As<RE::TESObjectWEAP>(); weapon && weapon->IsStaff()) {
//                spell = weapon->formEnchanting;
//                }
//            }
//
//            RE::ConsoleLog::GetSingleton()->Print("Hello, sdf!");
//            if (spell->GetFullName()) RE::ConsoleLog::GetSingleton()->Print((spell->GetFullName()));
//        }
//        func(a_source, a_event);
//    }
//    static inline REL::Relocation<decltype(thunk)> func;
//};