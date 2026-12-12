//=====================================================================
//  jliggsInstaller.cpp
//  One-click installer for the "jliggs" Witcher 3 cheat menu mod.
//
//  - Custom-shaped, per-pixel-alpha window (layered, GDI+), dark steel
//    and crimson theme, animated medallion + rising embers.
//  - Finds The Witcher 3 automatically (Steam libraries, GOG, Epic,
//    common folders) or lets the user pick the folder.
//  - Mod files are embedded in this exe: writes the script + menu XML
//    and registers the menu in dx11filelist.txt / dx12filelist.txt
//    (keeps their encoding, makes .bak backups).
//  - Uninstall removes everything again.
//
//  Build: Visual Studio, C++17 or newer, x64, Windows subsystem.
//  Needs admin rights: restarts itself elevated if it wasn't started that way.
//  (Also set Linker > Manifest File > UAC Execution Level = requireAdministrator.)
//=====================================================================

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <shlobj.h>

#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <random>
#include <cmath>
#include <functional>
#include <iterator>
#include <thread>
#include <atomic>
#include <mutex>
#include <cwctype>
#include <regex>
#include <cstdio>
#include <cstring>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "version.lib")

namespace fs = std::filesystem;
using namespace Gdiplus;

// Icon resource ID (see jliggsInstaller.rc)
#define IDI_APPICON 101

//=====================================================================
// Embedded mod files (generated)
//=====================================================================

static const char* const kScriptParts[] = {
R"JLG(/***********************************************************************/
/**  jliggs - in-game cheat menu (Options > jliggs)
/**  Next-gen (4.04+) script annotations: no vanilla files are edited.
/**
/**  Every cheat is independent: each one reads only its own setting.
/**  Esc menu > jliggs Cheats  (also under Options > jliggs)
/**  Toggles / multipliers = active while set, checked live.
/**  [Action] items        = pick it, close the menu,
/**                          it runs once and resets itself to Off.
/***********************************************************************/

// =====================================================================
// Config helpers
// =====================================================================

function JC_On( varName : name ) : bool
{
	var s : string;
	s = theGame.GetInGameConfigWrapper().GetVarValue( 'JustinCheats', varName );
	return s == "true" || s == "1";
}

function JC_Idx( varName : name ) : int
{
	return StringToInt( theGame.GetInGameConfigWrapper().GetVarValue( 'JustinCheats', varName ), 0 );
}

function JC_ResetToggle( varName : name )
{
	theGame.GetInGameConfigWrapper().SetVarValue( 'JustinCheats', varName, "false" );
}

function JC_ResetOption( varName : name )
{
	theGame.GetInGameConfigWrapper().SetVarValue( 'JustinCheats', varName, "0" );
}

// 1x, 2x, 3x, 5x, 10x
function JC_MultFromIdx( idx : int ) : float
{
	switch( idx )
	{
		case 1 : return 2.f;
		case 2 : return 3.f;
		case 3 : return 5.f;
		case 4 : return 10.f;
	}
	return 1.f;
}

// 100%, 75%, 50%, 25%, 150%, 200%
function JC_DmgTakenMult() : float
{
	switch( JC_Idx( 'JC_DmgTaken' ) )
	{
		case 1 : return 0.75f;
		case 2 : return 0.5f;
		case 3 : return 0.25f;
		case 4 : return 1.5f;
		case 5 : return 2.f;
	}
	return 1.f;
}

// 100%, 75%, 50%, 25%, 150%, 200%
function JC_GameSpeed() : float
{
	switch( JC_Idx( 'JC_GameSpeed' ) )
	{
		case 1 : return 0.75f;
		case 2 : return 0.5f;
		case 3 : return 0.25f;
		case 4 : return 1.5f;
		case 5 : return 2.f;
	}
	return 1.f;
}

// 100%, 125%, 150%, 200%
function JC_GeraltSpeed() : float
{
	switch( JC_Idx( 'JC_GeraltSpeed' ) )
	{
		case 1 : return 1.25f;
		case 2 : return 1.5f;
		case 3 : return 2.f;
	}
	return 1.f;
}

function JC_IsPlayerInv( inv : CInventoryComponent ) : bool
{
	return inv && thePlayer && inv.GetEntity() == thePlayer;
}

function JC_IsRiddenHorse( actor : CActor ) : bool
{
	var npc : CNewNPC;

	npc = (CNewNPC)actor;
	return npc && npc.IsHorse() && thePlayer && thePlayer.IsUsingHorse();
}

function JC_Msg( text : string )
{
	if( GetWitcherPlayer() )
		GetWitcherPlayer().DisplayHudMessage( "jliggs: " + text );
}

// =====================================================================
// COMBAT
// God mode / One-hit kills / damage multipliers
// =====================================================================

@wrapMethod(W3DamageManagerProcessor) function ProcessActionDamage_DealDamage()
{
	var mult : float;

	if( action && actorVictim && thePlayer )
	{
		// Geralt is the victim
		if( actorVictim == thePlayer && actorAttacker != thePlayer )
		{
			if( JC_On( 'JC_GodMode' ) )
			{
				action.processedDmg.vitalityDamage = 0;
				action.processedDmg.essenceDamage = 0;
			}
			else
			{
				mult = JC_DmgTakenMult();
				if( mult != 1.f )
				{
					action.processedDmg.vitalityDamage = action.processedDmg.vitalityDamage * mult;
					action.processedDmg.essenceDamage = action.processedDmg.essenceDamage * mult;
				}
			}
		}
		// Geralt is the attacker
		else if( actorAttacker == thePlayer && actorVictim != thePlayer )
		{
			if( JC_On( 'JC_OneHitKill' ) && actorVictim.GetAttitude( thePlayer ) == AIA_Hostile )
			{
				if( actorVictim.UsesVitality() )
					action.processedDmg.vitalityDamage = actorVictim.GetStatMax( BCS_Vitality ) * 10.f;
				if( actorVictim.UsesEssence() )
					action.processedDmg.essenceDamage = actorVictim.GetStatMax( BCS_Essence ) * 10.f;
			}
			else
			{
				mult = JC_MultFromIdx( JC_Idx( 'JC_DmgDealt' ) );
				if( mult != 1.f )
				{
					action.processedDmg.vitalityDamage = action.processedDmg.vitalityDamage * mult;
					action.processedDmg.essenceDamage = action.processedDmg.essenceDamage * mult;
				}
			}
		}
	}

	wrappedMethod();
}

// Always critical hits
@wrapMethod(W3PlayerWitcher) function GetCriticalHitChance( isLightAttack : bool, isHeavyAttack : bool, target : CActor, victimMonsterCategory : EMonsterCategory, isBolt : bool ) : float
{
	if( JC_On( 'JC_AlwaysCrit' ) )
		return 1.f;

	return wrappedMethod( isLightAttack, isHeavyAttack, target, victimMonsterCategory, isBolt );
}

// Immune to negative effects (knockdown, stagger, burning, poison, bleeding, freeze...)
@wrapMethod(W3EffectManager) function InternalAddEffect( effectType : EEffectType, creat : CGameplayEntity, srcName : string, optional inDuration : float, optional customVal : SAbilityAttributeValue, optional customAbilityName : name, optional customFXName : name, optional signEffect : bool, optional powerStatValue : SAbilityAttributeValue, optional customParams : W3BuffCustomParams, optional vibratePadLowFreq : float, optional vibratePadHighFreq : float ) : EEffectInteract
{
	if( thePlayer && owner == thePlayer && IsNegativeEffectType( effectType ) && JC_On( 'JC_NoDebuffs' ) )
		return EI_Deny;

	return wrappedMethod( effectType, creat, srcName, inDuration, customVal, customAbilityName, customFXName, signEffect, powerStatValue, customParams, vibratePadLowFreq, vibratePadHighFreq );
}

// =====================================================================
// GERALT'S STATS
// =====================================================================

// Infinite stamina
@wrapMethod(W3PlayerAbilityManager) function DrainStamina( action : EStaminaActionType, optional fixedCost : float, optional fixedDelay : float, optional abilityName : name, optional dt : float, optional costMult : float ) : float
{
	if( JC_On( 'JC_InfStamina' ) )
		return 0;

	return wrappedMethod( action, fixedCost, fixedDelay, abilityName, dt, costMult );
}

// Infinite horse stamina (base manager - used by Roach)
@wrapMethod(W3AbilityManager) function DrainStamina( action : EStaminaActionType, optional fixedCost : float, optional fixedDelay : float, optional abilityName : name, optional dt : float, optional costMult : float ) : float
{
	if( JC_IsRiddenHorse( owner ) && JC_On( 'JC_InfHorseStamina' ) )
		return 0;

	return wrappedMethod( action, fixedCost, fixedDelay, abilityName, dt, costMult );
}

// Never lose adrenaline
@wrapMethod(W3AbilityManager) function DrainFocus( amount : float )
{
	if( thePlayer && owner == thePlayer && JC_On( 'JC_InfAdrenaline' ) )
		return;

	wrappedMethod( amount );
}

// Infinite air underwater
@wrapMethod(W3AbilityManager) function DrainAir( cost : float, optional delay : float )
{
	if( thePlayer && owner == thePlayer && JC_On( 'JC_InfAir' ) )
		return;

	wrappedMethod( cost, delay );
}

// Horse never panics
@wrapMethod(W3AbilityManager) function AddPanic( amount : float )
{
	if( JC_IsRiddenHorse( owner ) && JC_On( 'JC_HorseNoPanic' ) )
		return;

	wrappedMethod( amount );
}

// No toxicity (potions/decoctions add none, and can always be drunk)
@wrapMethod(W3PlayerAbilityManager) function GainStat( stat : EBaseCharacterStats, amount : float )
{
	if( stat == BCS_Toxicity && amount > 0 && JC_On( 'JC_NoToxicity' ) )
		return;

	wrappedMethod( stat, amount );
}

@wrapMethod(W3PlayerWitcher) function ToxicityLowEnoughToDrinkPotion( slotid : EEquipmentSlots, optional itemId : SItemUniqueId ) : bool
{
	if( JC_On( 'JC_NoToxicity' ) )
		return true;

	return wrappedMethod( slotid, itemId );
}

// No fall damage
@wrapMethod(CR4Player) function ApplyFallingDamage( heightDiff : float, optional reducing : bool ) : float
{
	if( JC_On( 'JC_NoFallDamage' ) )
		return 0.f;

	return wrappedMethod( heightDiff, reducing );
}

// Always win Gwent - any lost or forfeited match is recorded as a win, so
// quests and opponents pay out the winner's rewards. Forfeiting (Esc) = instant win.
@wrapMethod(CR4Player) function SetGwintMinigameState( minigameState : EMinigameState )
{
	var s, lost, forfeit : int;

	if( JC_On( 'JC_AlwaysWinGwent' ) )
	{
		s = (int)minigameState;
		lost = (int)EMS_End_PlayerLost;
		forfeit = (int)EMS_End_PlayerForfeited;
		if( s == lost || s == forfeit || s == ( lost | forfeit ) )
			minigameState = EMS_End_PlayerWon;
	}

	wrappedMethod( minigameState );
}

// Meditate near enemies
@wrapMethod(W3PlayerWitcher) function CanMeditateHere() : bool
{
	if( JC_On( 'JC_MeditateAnywhere' ) )
		return true;

	return wrappedMethod();
}

// =====================================================================
// ITEMS & MONEY
// =====================================================================

// Infinite potions / bombs / decoctions
@wrapMethod(CInventoryComponent) function SingletonItemRemoveAmmo( itemID : SItemUniqueId, optional quantity : int )
{
	if( JC_IsPlayerInv( this ) && JC_On( 'JC_InfConsumables' ) )
		return;

	wrappedMethod( itemID, quantity );
}

// Infinite oil charges
@wrapMethod(W3Effect_Oil) function ReduceAmmo()
{
	if( thePlayer && target == thePlayer && JC_On( 'JC_InfOil' ) )
		return;

	wrappedMethod();
}

// No durability loss
@wrapMethod(CInventoryComponent) function ReduceItemDurability( itemId : SItemUniqueId, optional forced : bool ) : bool
{
	if( JC_IsPlayerInv( this ) && JC_On( 'JC_NoDurability' ) )
		return false;

	return wrappedMethod( itemId, forced );
}

// Crowns never spent
@wrapMethod(CInventoryComponent) function RemoveMoney( amount : int )
{
	if( JC_IsPlayerInv( this ) && JC_On( 'JC_FreeMoney' ) )
		return;

	wrappedMethod( amount );
}

// Weightless inventory
@wrapMethod(W3PlayerWitcher) function GetEncumbrance() : float
{
	if( JC_On( 'JC_Weightless' ) )
		return 0.f;

	return wrappedMethod();
}

// Indestructible boat
@wrapMethod(W3Boat) function GetCanBeDestroyed() : bool
{
	if( JC_On( 'JC_BoatGod' ) )
		return false;

	return wrappedMethod();
}

// =====================================================================
// XP multiplier
// =====================================================================

@addField(W3LevelManager) var jcBypassXPMult : bool;

@wrapMethod(W3LevelManager) function AddPoints( type : ESpendablePointType, amount : int, show : bool )
{
	var mult : float;

	if( type == EExperiencePoint && !jcBypassXPMult && amount > 0 )
	{
		mult = JC_MultFromIdx( JC_Idx( 'JC_XPMult' ) );
		if( mult != 1.f )
			amount = RoundMath( amount * mult );
	}

	wrappedMethod( type, amount, show );
}

// =====================================================================
// Game speed / Geralt speed (applied on menu close and on every load)
// =====================================================================

// Stored on W3PlayerWitcher (a script class) - fields can't be added to native classes like CR4Player.
@addField(W3PlayerWitcher) var jcAnimMultSet : bool;

function JC_SyncFact( id : string, on : bool )
{
	if( on && !FactsDoesExist( id ) )
		FactsAdd( id );
	else if( !on && FactsDoesExist( id ) )
		FactsRemove( id );
}

function JC_UnlockAllSkillSlots()
{
	var witcher : W3PlayerWitcher;
	var i : int;

	witcher = GetWitcherPlayer();
	if( !witcher )
		return;

	for( i = 0; i < witcher.GetSkillSlotsCount(); i += 1 )
		witcher.Debug_HAX_UnlockSkillSlot( i );
}

// The game recalculates skill-slot locks when a save loads - unlock again right after.
@wrapMethod(W3PlayerAbilityManager) function PostInit()
{
	var i : int;

	wrappedMethod();

	if( JC_On( 'JC_AllSkillSlots' ) && owner == GetWitcherPlayer() )
	{
		for( i = 0; i < GetSkillSlotsCount(); i += 1 )
			Debug_HAX_UnlockSkillSlot( i );
	}
}

function JC_ApplyPersistent()
{
	var gs, ps : float;
	var witcher : W3PlayerWitcher;

	witcher = GetWitcherPlayer();
	if( !thePlayer || !witcher )
		return;

	gs = JC_GameSpeed();
	if( gs == 1.f )
		theGame.RemoveTimeScale( 'jliggs_speed' );
	else
		theGame.SetTimeScale( gs, 'jliggs_speed', 0, false, true );

)JLG",
R"JLG(	// Infinite crossbow bolts / Like a Boss use the game's own debug facts
	JC_SyncFact( "debug_fact_inf_bolts", JC_On( 'JC_InfBolts' ) );
	JC_SyncFact( "player_is_the_boss", JC_On( 'JC_LikeABoss' ) );

	// Fast travel from anywhere on the map
	theGame.GetCommonMapManager().DBG_AllowFT( JC_On( 'JC_FTAnywhere' ) );

	// All skill slots unlocked (the game re-locks them on load, so re-apply)
	if( JC_On( 'JC_AllSkillSlots' ) )
		JC_UnlockAllSkillSlots();

	ps = JC_GeraltSpeed();
	if( ps != 1.f )
	{
		witcher.SetAnimationTimeMultiplier( ps );
		witcher.jcAnimMultSet = true;
	}
	else if( witcher.jcAnimMultSet )
	{
		witcher.SetAnimationTimeMultiplier( 1.f );
		witcher.jcAnimMultSet = false;
	}
}

// Runs every time a save is loaded / Geralt spawns
@wrapMethod(W3PlayerWitcher) function AddStartingSchematics()
{
	wrappedMethod();
	JC_ApplyPersistent();
}

// =====================================================================
// Menu title - the game looks titles up in its localization files,
// which don't know our menu, so set the label ourselves.
// (Same body as vanilla showOptionsPanel + JC_FixMenuTitle.)
// =====================================================================

@replaceMethod(CR4IngameMenu) function showOptionsPanel() : void
{
	var l_DataFlashArray : CScriptedFlashArray;

	if (theGame.GetPlatform() == Platform_PC || theGame.GetPlatform() == Platform_PC_GDK)
	{
		m_fxSetHardwareCursorOn.InvokeSelfOneArg(FlashArgBool(mInGameConfigWrapper.GetVarValue('Rendering', 'HardwareCursor')));
	}

	l_DataFlashArray = IngameMenu_FillOptionsSubMenuData(m_flashValueStorage, isMainMenu);

	JC_FixMenuTitle( l_DataFlashArray );

	m_initialSelectionsToIgnore = 1;
	OnPlaySoundEvent( "gui_global_panel_open" );

	m_flashValueStorage.SetFlashArray( "ingamemenu.options.entries", l_DataFlashArray );

	curMenuDepth = depthOptions;
	theTelemetry.NoticeMenuDepth(curMenuDepth);
}

function JC_FixMenuTitle( entries : CScriptedFlashArray )
{
	var obj : CScriptedFlashObject;

	if( !entries )
		return;

	if( GetObjectFromArrayWithLabel( entries, "id", "JustinCheats", obj ) )
	{
		obj.SetMemberFlashString( "label", "jliggs" );
		obj.SetMemberFlashString( "listTitle", "jliggs" );
	}
}

// =====================================================================
// Pause menu entry: "jliggs Cheats" right under Options
// (same pattern the game uses for its DLC options list)
// =====================================================================

@wrapMethod(IngameMenuStructureCreator) function PopulateMenuData() : CScriptedFlashArray
{
	var entries		: CScriptedFlashArray;
	var cheats		: CScriptedFlashObject;
	var cfg			: CInGameConfigWrapper;
	var groupIdx	: int;
	var i, insertAt	: int;
	var objs		: array< CScriptedFlashObject >;
	var obj			: CScriptedFlashObject;

	entries = wrappedMethod();
	if( !entries )
		return entries;

	// find our settings group
	cfg = (CInGameConfigWrapper)theGame.GetInGameConfigWrapper();
	groupIdx = -1;
	for( i = 0; i < cfg.GetGroupsNum(); i += 1 )
	{
		if( cfg.GetGroupName( i ) == 'JustinCheats' )
		{
			groupIdx = i;
			break;
		}
	}
	if( groupIdx < 0 )
		return entries;

	// build the entry with all cheats inside it
	cheats = CreateMenuItem( "jliggs_cheats", "jliggs_cheats", NameToFlashUInt( 'JliggsCheats' ), IGMActionType_MenuLastHolder, true );
	cheats.SetMemberFlashString( "label", "jliggs Cheats" );
	cheats.SetMemberFlashString( "listTitle", "jliggs Cheats" );
	if( !IngameMenu_FillSubMenuOptionsList( m_flashValueStorage, groupIdx, 'JustinCheats', cheats ) )
		return entries;

	// insert it right after Options
	insertAt = entries.GetLength();
	for( i = 0; i < entries.GetLength(); i += 1 )
	{
		obj = entries.GetElementFlashObject( i );
		objs.PushBack( obj );
		if( obj && obj.GetMemberFlashString( "id" ) == "mainmenu_options" )
			insertAt = i + 1;
	}

	entries.ClearElements();
	for( i = 0; i < objs.Size(); i += 1 )
	{
		if( i == insertAt )
			entries.PushBackFlashObject( cheats );
		entries.PushBackFlashObject( objs[i] );
	}
	if( insertAt >= objs.Size() )
		entries.PushBackFlashObject( cheats );

	return entries;
}

// =====================================================================
// [Action] cheats - run once when you back out of the options panel
// =====================================================================

@wrapMethod(CR4IngameMenu) function SaveChangedSettings()
{
	wrappedMethod();

	if( !isMainMenu )
	{
		JC_RunActions();
		JC_ApplyPersistent();
	}
}

function JC_RunActions()
{
	var ran : bool;
	var idx : int;

	if( !thePlayer || !GetWitcherPlayer() )
		return;

	// --- simple on/off actions ---
	if( JC_On( 'JC_ActHeal' ) )			{ JC_DoFullHeal();			JC_ResetToggle( 'JC_ActHeal' );			ran = true; }
	if( JC_On( 'JC_ActAdrenaline' ) )	{ JC_DoFillAdrenaline();	JC_ResetToggle( 'JC_ActAdrenaline' );	ran = true; }
	if( JC_On( 'JC_ActCleanse' ) )		{ JC_DoCleanse();			JC_ResetToggle( 'JC_ActCleanse' );		ran = true; }
	if( JC_On( 'JC_ActRepair' ) )		{ JC_DoRepairAll();			JC_ResetToggle( 'JC_ActRepair' );		ran = true; }
	if( JC_On( 'JC_ActRefill' ) )		{ JC_DoRefill();			JC_ResetToggle( 'JC_ActRefill' );		ran = true; }
	if( JC_On( 'JC_ActKillAll' ) )		{ JC_DoKillAll();			JC_ResetToggle( 'JC_ActKillAll' );		ran = true; }
	if( JC_On( 'JC_ActKillTarget' ) )	{ JC_DoKillTarget();		JC_ResetToggle( 'JC_ActKillTarget' );	ran = true; }
	if( JC_On( 'JC_ActTeleport' ) )		{ JC_DoTeleportToPin();		JC_ResetToggle( 'JC_ActTeleport' );		ran = true; }
	if( JC_On( 'JC_ActKnockdown' ) )	{ JC_DoKnockdownAll();		JC_ResetToggle( 'JC_ActKnockdown' );	ran = true; }
	if( JC_On( 'JC_ActCalmGuards' ) )	{ FactsRemove( "guards_alerted" ); JC_Msg( "guards calmed down" ); JC_ResetToggle( 'JC_ActCalmGuards' ); ran = true; }

	// --- amount actions (option 0 = Off) ---
	idx = JC_Idx( 'JC_ActMoney' );
	if( idx > 0 )		{ JC_DoAddMoney( idx );		JC_ResetOption( 'JC_ActMoney' );		ran = true; }

	idx = JC_Idx( 'JC_ActLevel' );
	if( idx > 0 )		{ JC_DoLevelUp( idx );		JC_ResetOption( 'JC_ActLevel' );		ran = true; }

	idx = JC_Idx( 'JC_ActSkillPts' );
	if( idx > 0 )		{ JC_DoSkillPoints( idx );	JC_ResetOption( 'JC_ActSkillPts' );		ran = true; }

	idx = JC_Idx( 'JC_ActTime' );
	if( idx > 0 )		{ JC_DoSetTime( idx );		JC_ResetOption( 'JC_ActTime' );			ran = true; }

	idx = JC_Idx( 'JC_ActWeather' );
	if( idx > 0 )		{ JC_DoSetWeather( idx );	JC_ResetOption( 'JC_ActWeather' );		ran = true; }

	idx = JC_Idx( 'JC_ActGive' );
	if( idx > 0 )		{ JC_DoGive( idx );			JC_ResetOption( 'JC_ActGive' );			ran = true; }

	idx = JC_Idx( 'JC_ActUnlock' );
	if( idx > 0 )		{ JC_DoUnlock( idx );		JC_ResetOption( 'JC_ActUnlock' );		ran = true; }

	if( ran )
		theGame.SaveUserSettings();
}

function JC_DoFullHeal()
{
	thePlayer.GainStat( BCS_Vitality, thePlayer.GetStatMax( BCS_Vitality ) );
	thePlayer.GainStat( BCS_Stamina, thePlayer.GetStatMax( BCS_Stamina ) );
	thePlayer.DrainToxicity( thePlayer.GetStat( BCS_Toxicity ) );
}

function JC_DoFillAdrenaline()
{
	thePlayer.GainStat( BCS_Focus, thePlayer.GetStatMax( BCS_Focus ) );
}

function JC_DoCleanse()
{
	var buffs : array< CBaseGameplayEffect >;
	var i : int;
	var t : EEffectType;

	buffs = thePlayer.GetBuffs();
	for( i = 0; i < buffs.Size(); i += 1 )
	{
		if( !buffs[i] )
			continue;

		t = buffs[i].GetEffectType();
		if( IsNegativeEffectType( t ) )
			thePlayer.RemoveBuff( t, true );
	}
}

// 1,000 / 10,000 / 100,000 / 1,000,000
function JC_DoAddMoney( idx : int )
{
	var amount : int;

	switch( idx )
	{
		case 1 : amount = 1000;		break;
		case 2 : amount = 10000;	break;
		case 3 : amount = 100000;	break;
		case 4 : amount = 1000000;	break;
		default : return;
	}

	thePlayer.inv.AddMoney( amount );
}

function JC_LevelUpOnce() : bool
{
	var witcher : W3PlayerWitcher;
	var exp, before : int;

	witcher = GetWitcherPlayer();
	if( witcher.GetLevel() >= witcher.GetMaxLevel() )
		return false;

	exp = witcher.GetTotalExpForNextLevel() - witcher.GetPointsTotal( EExperiencePoint );
	if( exp <= 0 )
		return false;

	before = witcher.GetLevel();

	witcher.levelManager.jcBypassXPMult = true;
	witcher.AddPoints( EExperiencePoint, exp, false );
	witcher.levelManager.jcBypassXPMult = false;

	return witcher.GetLevel() != before;
}

// +1 / +5 / +10 / Max level
function JC_DoLevelUp( idx : int )
{
	var times, i : int;

	switch( idx )
	{
		case 1 : times = 1;		break;
		case 2 : times = 5;		break;
		case 3 : times = 10;	break;
		case 4 : times = 200;	break;
		default : return;
	}

	for( i = 0; i < times; i += 1 )
	{
		if( !JC_LevelUpOnce() )
			break;
	}
}

// 1 / 5 / 10 / 50
function JC_DoSkillPoints( idx : int )
{
	var amount : int;

	switch( idx )
	{
		case 1 : amount = 1;	break;
		case 2 : amount = 5;	break;
		case 3 : amount = 10;	break;
		case 4 : amount = 50;	break;
		default : return;
	}

	GetWitcherPlayer().levelManager.AddPoints( ESkillPoint, amount, true );
}

function JC_DoRepairAll()
{
	var inv : CInventoryComponent;
	var items : array< SItemUniqueId >;
	var i : int;

	inv = thePlayer.inv;
	inv.GetAllItems( items );

	for( i = 0; i < items.Size(); i += 1 )
	{
		if( inv.HasItemDurability( items[i] ) )
			inv.SetItemDurabilityScript( items[i], inv.GetItemMaxDurability( items[i] ) );
	}
}

function JC_DoRefill()
{
	thePlayer.inv.SingletonItemsRefillAmmoNoAlco();
}

function JC_DoKillAll()
{
	var actors : array< CActor >;
	var npc : CNewNPC;
	var i : int;

	actors = GetActorsInRange( thePlayer, 30.f );

	for( i = 0; i < actors.Size(); i += 1 )
	{
		npc = (CNewNPC)actors[i];
		if( npc && npc.IsAlive() && npc.GetAttitude( thePlayer ) == AIA_Hostile )
			npc.Kill( 'Debug' );
	}
}

function JC_DoKillTarget()
{
	var target : CActor;

	target = thePlayer.GetTarget();
	if( target && target != thePlayer && target.IsAlive() )
		target.Kill( 'Debug' );
	else
		JC_Msg( "no target - lock on to an enemy first" );
}

// Teleports to your first custom map pin (works across regions too)
function JC_DoTeleportToPin()
{
	var mapManager		: CCommonMapManager;
	var currWorld		: CWorld;
	var destWorldPath	: string;
	var id, type		: int;
	var area			: name;
	var position		: Vector;
	var rotation		: EulerAngles;

	mapManager = theGame.GetCommonMapManager();
	currWorld = theGame.GetWorld();

	if( mapManager.GetUserMapPinCount() <= 0 || !mapManager.GetUserMapPinByIndex( 0, id, area, position.X, position.Y, type ) )
	{
		JC_Msg( "place a pin on the map first" );
		return;
	}

	destWorldPath = mapManager.GetWorldPathFromAreaType( area );

	if( destWorldPath == "" || destWorldPath == currWorld.GetPath() )
	{
		currWorld.NavigationComputeZ( position, -500.f, 500.f, position.Z );
		currWorld.NavigationFindSafeSpot( position, 0.5f, 20.f, position );

		thePlayer.Teleport( position );

		if( !currWorld.NavigationComputeZ( position, -500.f, 500.f, position.Z ) )
			thePlayer.AddTimer( 'DebugWaitForNavigableTerrain', 1.f, true );
	}
	else
	{
		theGame.ScheduleWorldChangeToPosition( destWorldPath, position, rotation );
		thePlayer.AddTimer( 'DebugWaitForNavigableTerrain', 1.f, true, , , true );
	}
}

// Dawn 6:00 / Noon 12:00 / Dusk 19:00 / Midnight 0:00 (always moves forward)
function JC_DoSetTime( idx : int )
{
	var now : GameTime;
	var days, hour : int;

	switch( idx )
	{
		case 1 : hour = 6;	break;
		case 2 : hour = 12;	break;
		case 3 : hour = 19;	break;
		case 4 : hour = 0;	break;
		default : return;
	}

	now = theGame.GetGameTime();
	days = GameTimeDays( now );

	if( hour <= GameTimeHours( now ) )
		days += 1;

	theGame.SetGameTime( GameTimeCreate( days, hour, 0, 0 ), true );
}

// Clear / Light Clouds / Heavy Clouds / Fog / Light Rain / Storm / Snow
function JC_DoSetWeather( idx : int )
{
	var w : name;

	switch( idx )
	{
		case 1 : w = 'WT_Clear';			break;
		case 2 : w = 'WT_Light_Clouds';		break;
		case 3 : w = 'WT_Heavy_Clouds';		break;
		case 4 : w = 'WT_Fog';				break;
		case 5 : w = 'WT_Light_Rain';		break;
		case 6 : w = 'WT_Rain_Storm';		break;
		case 7 : w = 'WT_Snow';				break;
		default : return;
	}

	if( !RequestWeatherChangeTo( w, 1.f, false ) )
)JLG",
R"JLG(		JC_Msg( "that weather isn't available in this region" );
}

// =====================================================================
// More actions
// =====================================================================

function JC_DoKnockdownAll()
{
	var actors : array< CActor >;
	var npc : CNewNPC;
	var i, n : int;

	actors = GetActorsInRange( thePlayer, 30.f );
	for( i = 0; i < actors.Size(); i += 1 )
	{
		npc = (CNewNPC)actors[i];
		if( npc && npc.IsAlive() && npc.GetAttitude( thePlayer ) == AIA_Hostile )
		{
			npc.AddEffectDefault( EET_HeavyKnockdown, thePlayer, "jliggs" );
			n += 1;
		}
	}
	JC_Msg( "knocked down " + n + " enemies" );
}

// Crafting materials / Alchemy ingredients / Potions, oils & bombs / Runes & glyphs /
// Repair kits / Witcher gear sets / Crossbow bolts / All Gwent cards / Dyes
function JC_DoGive( idx : int )
{
	switch( idx )
	{
		case 1 : JC_Cmd_addcraftingingre( 20 );								JC_Msg( "crafting materials added" ); break;
		case 2 : JC_Cmd_addherbs( 20, true ); JC_Cmd_addmutageningredients();	JC_Msg( "alchemy ingredients added" ); break;
		case 3 : JC_Cmd_addpotions(); JC_Cmd_addoils(); JC_Cmd_addbombs( true );	JC_Msg( "potions, oils and bombs added" ); break;
		case 4 : JC_Cmd_addupgrades( 3, true );								JC_Msg( "runes and glyphs added" ); break;
		case 5 : JC_Cmd_addrepairkits();										JC_Msg( "repair kits added" ); break;
		case 6 : JC_Cmd_addsets();											JC_Msg( "witcher gear sets added" ); break;
		case 7 : JC_Cmd_addbolts( false );									JC_Msg( "crossbow bolts added" ); break;
		case 8 : AddAllGwentCards();											JC_Msg( "all Gwent cards added" ); break;
		case 9 : JC_Cmd_adddye();												JC_Msg( "dyes added" ); break;
	}
}

// Crafting diagrams / Alchemy recipes / Mutations / Fast travel points / Bestiary
function JC_DoUnlock( idx : int )
{
	var pam : W3PlayerAbilityManager;
	var i : int;

	switch( idx )
	{
		case 1 :
			JC_Cmd_learnallschematics();
			JC_Msg( "all crafting diagrams learned" );
			break;
		case 2 :
			JC_Cmd_addrecipespotions(); JC_Cmd_addrecipespotions2(); JC_Cmd_addrecipesoils();
			JC_Cmd_addrecipesbombs(); JC_Cmd_addmutagenrecipes();
			JC_Msg( "all alchemy recipes learned" );
			break;
		case 3 :
			GetWitcherPlayer().MutationSystemEnable( true );
			pam = (W3PlayerAbilityManager)GetWitcherPlayer().abilityManager;
			if( pam )
			{
				for( i = 12; i > 0; i -= 1 )
					pam.DEBUG_DevelopAndEquipMutation( i );
			}
			JC_Msg( "all mutations unlocked" );
			break;
		case 4 :
			theGame.GetCommonMapManager().DBG_ShowAllFT( true );
			JC_Msg( "all fast travel points revealed" );
			break;
		case 5 :
			JC_Cmd_activateAllGlossaryBeastiary();
			JC_Msg( "bestiary completed" );
			break;
	}
}

// =====================================================================
// Item / unlock helpers - copied from the game's own developer commands
// (temp.ws), renamed JC_Cmd_*, with the "open a menu" calls removed.
// =====================================================================

function JC_NoOp() {}

function JC_Cmd_addcraftingingre(optional quantity : int)
{
	if(quantity == 0)
		quantity = 20;

	thePlayer.inv.AddAnItem('Alghoul bone marrow',quantity);
	thePlayer.inv.AddAnItem('Amethyst dust',quantity);
	thePlayer.inv.AddAnItem('Arachas eyes',quantity);
	thePlayer.inv.AddAnItem('Arachas venom',quantity);
	thePlayer.inv.AddAnItem('Basilisk hide',quantity);
	thePlayer.inv.AddAnItem('Basilisk venom',quantity);
	thePlayer.inv.AddAnItem('Bear pelt',quantity);
	thePlayer.inv.AddAnItem('Berserker pelt',quantity);
	thePlayer.inv.AddAnItem('Coal',quantity);
	thePlayer.inv.AddAnItem('Cockatrice egg',quantity);
	thePlayer.inv.AddAnItem('Cotton',quantity);
	thePlayer.inv.AddAnItem('Crystalized essence',quantity);
	thePlayer.inv.AddAnItem('Cyclops eye',quantity);
	thePlayer.inv.AddAnItem('Czart hide',quantity);
	thePlayer.inv.AddAnItem('Dark iron ingot',quantity);
	thePlayer.inv.AddAnItem('Dark iron ore',quantity);
	thePlayer.inv.AddAnItem('Deer hide',quantity);
	thePlayer.inv.AddAnItem('Diamond dust',quantity);
	thePlayer.inv.AddAnItem('Draconide leather',quantity);
	thePlayer.inv.AddAnItem('Dragon scales',quantity);
	thePlayer.inv.AddAnItem('Drowned dead tongue',quantity);
	thePlayer.inv.AddAnItem('Drowner brain',quantity);
	thePlayer.inv.AddAnItem('Dwimeryte ingot',quantity);
	thePlayer.inv.AddAnItem('Dwimeryte ore',quantity);
	thePlayer.inv.AddAnItem('Elemental essence',quantity);
	thePlayer.inv.AddAnItem('Elemental rune',quantity);
	thePlayer.inv.AddAnItem('Emerald dust',quantity);
	thePlayer.inv.AddAnItem('Endriag chitin plates',quantity);
	thePlayer.inv.AddAnItem('Endriag embryo',quantity);
	thePlayer.inv.AddAnItem('Fiend eye',quantity);
	thePlayer.inv.AddAnItem('Forgotten soul',quantity);
	thePlayer.inv.AddAnItem('Forktail hide',quantity);
	thePlayer.inv.AddAnItem('Gargoyle Dust',quantity);
	thePlayer.inv.AddAnItem('Gargoyle Heart',quantity);
	thePlayer.inv.AddAnItem('Ghoul blood',quantity);
	thePlayer.inv.AddAnItem('Glowing ore',quantity);
	thePlayer.inv.AddAnItem('Goat hide',quantity);
	thePlayer.inv.AddAnItem('Golem heart',quantity);
	thePlayer.inv.AddAnItem('Gryphon egg',quantity);
	thePlayer.inv.AddAnItem('Gryphon feathers',quantity);
	thePlayer.inv.AddAnItem('Hag teeth',quantity);
	thePlayer.inv.AddAnItem('Hardened leather',quantity);
	thePlayer.inv.AddAnItem('Hardened timber',quantity);
	thePlayer.inv.AddAnItem('Harpy feathers',quantity);
	thePlayer.inv.AddAnItem('Horse hide',quantity);
	thePlayer.inv.AddAnItem('Iron ore',quantity);
	thePlayer.inv.AddAnItem('Lamia lock of hair',quantity);
	thePlayer.inv.AddAnItem('Leather straps',quantity);
	thePlayer.inv.AddAnItem('Leather',quantity);
	thePlayer.inv.AddAnItem('Leshy resin',quantity);
	thePlayer.inv.AddAnItem('Linen',quantity);
	thePlayer.inv.AddAnItem('Meteorite ingot',quantity);
	thePlayer.inv.AddAnItem('Meteorite ore',quantity);
	thePlayer.inv.AddAnItem('Necrophage skin',quantity);
	thePlayer.inv.AddAnItem('Nekker blood',quantity);
	thePlayer.inv.AddAnItem('Nekker heart',quantity);
	thePlayer.inv.AddAnItem('Nightwraith dark essence',quantity);
	thePlayer.inv.AddAnItem('Noonwraith light essence',quantity);
	thePlayer.inv.AddAnItem('Oil',quantity);
	thePlayer.inv.AddAnItem('Phosphorescent crystal',quantity);
	thePlayer.inv.AddAnItem('Pig hide',quantity);
	thePlayer.inv.AddAnItem('Pure silver',quantity);
	thePlayer.inv.AddAnItem('Rabbit pelt',quantity);
	thePlayer.inv.AddAnItem('Rotfiend blood',quantity);
	thePlayer.inv.AddAnItem('Sapphire dust',quantity);
	thePlayer.inv.AddAnItem('Shattered core',quantity);
	thePlayer.inv.AddAnItem('Silk',quantity);
	thePlayer.inv.AddAnItem('Silver ingot',quantity);
	thePlayer.inv.AddAnItem('Silver mineral',quantity);
	thePlayer.inv.AddAnItem('Silver ore',quantity);
	thePlayer.inv.AddAnItem('Siren vocal cords',quantity);
	thePlayer.inv.AddAnItem('Specter dust',quantity);
	thePlayer.inv.AddAnItem('Steel ingot',quantity);
	thePlayer.inv.AddAnItem('Steel plate',quantity);
	thePlayer.inv.AddAnItem('String',quantity);
	thePlayer.inv.AddAnItem('Thread',quantity);
	thePlayer.inv.AddAnItem('Timber',quantity);
	thePlayer.inv.AddAnItem('Troll skin',quantity);
	thePlayer.inv.AddAnItem('Twine',quantity);
	thePlayer.inv.AddAnItem('Vampire fang',quantity);
	thePlayer.inv.AddAnItem('Vampire saliva',quantity);
	thePlayer.inv.AddAnItem('Venom extract',quantity);
	thePlayer.inv.AddAnItem('Water essence',quantity);
	thePlayer.inv.AddAnItem('Werewolf pelt',quantity);
	thePlayer.inv.AddAnItem('Werewolf saliva',quantity);
	thePlayer.inv.AddAnItem('White bear pelt',quantity);
	thePlayer.inv.AddAnItem('White wolf pelt',quantity);
	thePlayer.inv.AddAnItem('Wolf liver',quantity);
	thePlayer.inv.AddAnItem('Wolf pelt',quantity);
	thePlayer.inv.AddAnItem('Wyvern egg',quantity);
	thePlayer.inv.AddAnItem('Wyvern plate',quantity);
}

function JC_Cmd_addherbs(optional cnt : int, optional noMenu : bool)
{
	if(cnt == 0)
		cnt = 1;

	thePlayer.inv.AddAnItem('Allspice root',cnt);
	thePlayer.inv.AddAnItem('Arenaria',cnt);
	thePlayer.inv.AddAnItem('Balisse fruit',cnt);
	thePlayer.inv.AddAnItem('Beggartick blossoms',cnt);
	thePlayer.inv.AddAnItem('Berbercane fruit',cnt);
	thePlayer.inv.AddAnItem('Bison Grass',cnt);
	thePlayer.inv.AddAnItem('Bloodmoss',cnt);
	thePlayer.inv.AddAnItem('Blowbill',cnt);
	thePlayer.inv.AddAnItem('Bryonia',cnt);
	thePlayer.inv.AddAnItem('Buckthorn',cnt);
	thePlayer.inv.AddAnItem('Celandine',cnt);
	thePlayer.inv.AddAnItem('Cortinarius',cnt);
	thePlayer.inv.AddAnItem('Crows eye',cnt);
	thePlayer.inv.AddAnItem('Ergot seeds',cnt);
	thePlayer.inv.AddAnItem('Fools parsley leaves',cnt);
	thePlayer.inv.AddAnItem('Ginatia petals',cnt);
	thePlayer.inv.AddAnItem('Green mold',cnt);
	thePlayer.inv.AddAnItem('Han',cnt);
	thePlayer.inv.AddAnItem('Hellebore petals',cnt);
	thePlayer.inv.AddAnItem('Honeysuckle',cnt);
	thePlayer.inv.AddAnItem('Hop umbels',cnt);
	thePlayer.inv.AddAnItem('Hornwort',cnt);
	thePlayer.inv.AddAnItem('Longrube',cnt);
	thePlayer.inv.AddAnItem('Mandrake root',cnt);
	thePlayer.inv.AddAnItem('Mistletoe',cnt);
	thePlayer.inv.AddAnItem('Moleyarrow',cnt);
	thePlayer.inv.AddAnItem('Nostrix',cnt);
	thePlayer.inv.AddAnItem('Pigskin puffball',cnt);
	thePlayer.inv.AddAnItem('Pringrape',cnt);
	thePlayer.inv.AddAnItem('Ranogrin',cnt);
	thePlayer.inv.AddAnItem('Ribleaf',cnt);
	thePlayer.inv.AddAnItem('Sewant mushrooms',cnt);
	thePlayer.inv.AddAnItem('Verbena',cnt);
	thePlayer.inv.AddAnItem('White myrtle',cnt);
	thePlayer.inv.AddAnItem('Wolfsbane',cnt);

	if(!noMenu)
		JC_NoOp();
}

function JC_Cmd_addmutageningredients()
{
	thePlayer.inv.AddAnItem('Lesser mutagen red',1);
	thePlayer.inv.AddAnItem('Lesser mutagen green',1);
	thePlayer.inv.AddAnItem('Lesser mutagen blue',1);
	thePlayer.inv.AddAnItem('Katakan mutagen',1);
	thePlayer.inv.AddAnItem('Arachas mutagen',1);
	thePlayer.inv.AddAnItem('Cockatrice mutagen',1);
	thePlayer.inv.AddAnItem('Volcanic Gryphon mutagen',1);
	thePlayer.inv.AddAnItem('Gryphon mutagen',1);
	thePlayer.inv.AddAnItem('Water Hag mutagen',1);
	thePlayer.inv.AddAnItem('Nightwraith mutagen',1);
	thePlayer.inv.AddAnItem('Ekimma mutagen',1);
	thePlayer.inv.AddAnItem('Czart mutagen',1);
	thePlayer.inv.AddAnItem('Fogling 1 mutagen',1);
	thePlayer.inv.AddAnItem('Wyvern mutagen',1);
	thePlayer.inv.AddAnItem('Doppler mutagen',1);
	thePlayer.inv.AddAnItem('Troll mutagen',1);
	thePlayer.inv.AddAnItem('Noonwraith mutagen',1);
	thePlayer.inv.AddAnItem('Succubus mutagen',1);
	thePlayer.inv.AddAnItem('Fogling 2 mutagen',1);
	thePlayer.inv.AddAnItem('Fiend mutagen',1);
	thePlayer.inv.AddAnItem('Forktail mutagen',1);
	thePlayer.inv.AddAnItem('Grave Hag mutagen',1);
	thePlayer.inv.AddAnItem('Wraith mutagen',1);
	thePlayer.inv.AddAnItem('Dao mutagen',1);
	thePlayer.inv.AddAnItem('Lamia mutagen',1);
	thePlayer.inv.AddAnItem('Ancient Leshy mutagen',1);
	thePlayer.inv.AddAnItem('Basilisk mutagen',1);
	thePlayer.inv.AddAnItem('Werewolf mutagen',1);
	thePlayer.inv.AddAnItem('Nekker Warrior mutagen',1);
	thePlayer.inv.AddAnItem('Leshy mutagen',1);
}

function JC_Cmd_addpotions()
{
	var inv : CInventoryComponent;
	var arr : array<SItemUniqueId>;

	inv = thePlayer.inv;
	arr = inv.AddAnItem('Black Blood 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Black Blood 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Black Blood 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Blizzard 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Blizzard 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Blizzard 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Cat 1');
)JLG",
R"JLG(	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Cat 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Cat 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Full Moon 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Full Moon 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Full Moon 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Golden Oriole 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Golden Oriole 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Golden Oriole 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Killer Whale 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Maribor Forest 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Maribor Forest 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Maribor Forest 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Petri Philtre 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Petri Philtre 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Petri Philtre 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Swallow 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Swallow 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Swallow 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Tawny Owl 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Tawny Owl 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Tawny Owl 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Thunderbolt 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Thunderbolt 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Thunderbolt 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('White Honey 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('White Honey 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('White Honey 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('White Raffards Decoction 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('White Raffards Decoction 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('White Raffards Decoction 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
}

function JC_Cmd_addoils()
{
	var inv : CInventoryComponent;
	var arr : array<SItemUniqueId>;

	inv = thePlayer.inv;

	arr = inv.AddAnItem('Beast Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Beast Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Beast Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Cursed Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Cursed Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Cursed Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Hanged Man Venom 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Hanged Man Venom 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Hanged Man Venom 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Hybrid Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Hybrid Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Hybrid Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Insectoid Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Insectoid Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Insectoid Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Magicals Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Magicals Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Magicals Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Necrophage Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Necrophage Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Necrophage Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Specter Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Specter Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Specter Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Vampire Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Vampire Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Vampire Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Draconide Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Draconide Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Draconide Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Ogre Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Ogre Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Ogre Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Relic Oil 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Relic Oil 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = inv.AddAnItem('Relic Oil 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
}

function JC_Cmd_addbombs(optional notInfinite : bool)
{
	var arr : array<SItemUniqueId>;

	if(!notInfinite)
	{
		FactsAdd("debug_fact_inf_bombs");
	}

	arr = thePlayer.inv.AddAnItem('Samum 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Samum 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Samum 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dwimeritium Bomb 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dwimeritium Bomb 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dwimeritium Bomb 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dancing Star 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dancing Star 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dancing Star 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Devils Puffball 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Devils Puffball 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Devils Puffball 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dragons Dream 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dragons Dream 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Dragons Dream 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Silver Dust Bomb 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Silver Dust Bomb 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Silver Dust Bomb 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('White Frost 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('White Frost 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('White Frost 3');
)JLG",
R"JLG(	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));

	arr = thePlayer.inv.AddAnItem('Grapeshot 2');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Grapeshot 3');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
	arr = thePlayer.inv.AddAnItem('Grapeshot 1');
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));

	thePlayer.EquipItem(arr[0], EES_Petard1);
	GetWitcherPlayer().SelectQuickslotItem( EES_Petard1 );
}

function JC_Cmd_addupgrades(optional count : int, optional dontOpenUI : bool)
{
	if(count == 0)
		count = 1;

	thePlayer.inv.AddAnItem('Rune stribog lesser', count);
	thePlayer.inv.AddAnItem('Rune stribog', count);
	thePlayer.inv.AddAnItem('Rune stribog greater', count);
	thePlayer.inv.AddAnItem('Rune dazhbog lesser', count);
	thePlayer.inv.AddAnItem('Rune dazhbog', count);
	thePlayer.inv.AddAnItem('Rune dazhbog greater', count);
	thePlayer.inv.AddAnItem('Rune devana lesser', count);
	thePlayer.inv.AddAnItem('Rune devana', count);
	thePlayer.inv.AddAnItem('Rune devana greater', count);
	thePlayer.inv.AddAnItem('Rune zoria lesser', count);
	thePlayer.inv.AddAnItem('Rune zoria', count);
	thePlayer.inv.AddAnItem('Rune zoria greater', count);
	thePlayer.inv.AddAnItem('Rune morana lesser', count);
	thePlayer.inv.AddAnItem('Rune morana', count);
	thePlayer.inv.AddAnItem('Rune morana greater', count);
	thePlayer.inv.AddAnItem('Rune triglav lesser', count);
	thePlayer.inv.AddAnItem('Rune triglav', count);
	thePlayer.inv.AddAnItem('Rune triglav greater', count);
	thePlayer.inv.AddAnItem('Rune svarog lesser', count);
	thePlayer.inv.AddAnItem('Rune svarog', count);
	thePlayer.inv.AddAnItem('Rune svarog greater', count);
	thePlayer.inv.AddAnItem('Rune veles lesser', count);
	thePlayer.inv.AddAnItem('Rune veles', count);
	thePlayer.inv.AddAnItem('Rune veles greater', count);
	thePlayer.inv.AddAnItem('Rune perun lesser', count);
	thePlayer.inv.AddAnItem('Rune perun', count);
	thePlayer.inv.AddAnItem('Rune perun greater', count);
	thePlayer.inv.AddAnItem('Rune elemental lesser', count);
	thePlayer.inv.AddAnItem('Rune elemental', count);
	thePlayer.inv.AddAnItem('Rune elemental greater', count);
	thePlayer.inv.AddAnItem('Rune tvarog', count);
	thePlayer.inv.AddAnItem('Rune pierog', count);

	thePlayer.inv.AddAnItem('Glyph aard lesser', count);
	thePlayer.inv.AddAnItem('Glyph aard', count);
	thePlayer.inv.AddAnItem('Glyph aard greater', count);
	thePlayer.inv.AddAnItem('Glyph axii lesser', count);
	thePlayer.inv.AddAnItem('Glyph axii', count);
	thePlayer.inv.AddAnItem('Glyph axii greater', count);
	thePlayer.inv.AddAnItem('Glyph igni lesser', count);
	thePlayer.inv.AddAnItem('Glyph igni', count);
	thePlayer.inv.AddAnItem('Glyph igni greater', count);
	thePlayer.inv.AddAnItem('Glyph quen lesser', count);
	thePlayer.inv.AddAnItem('Glyph quen', count);
	thePlayer.inv.AddAnItem('Glyph quen greater', count);
	thePlayer.inv.AddAnItem('Glyph yrden lesser', count);
	thePlayer.inv.AddAnItem('Glyph yrden', count);
	thePlayer.inv.AddAnItem('Glyph yrden greater', count);
	thePlayer.inv.AddAnItem('Glyph warding lesser', count);
	thePlayer.inv.AddAnItem('Glyph warding', count);
	thePlayer.inv.AddAnItem('Glyph warding greater', count);
	thePlayer.inv.AddAnItem('Glyph binding lesser', count);
	thePlayer.inv.AddAnItem('Glyph binding', count);
	thePlayer.inv.AddAnItem('Glyph binding greater', count);
	thePlayer.inv.AddAnItem('Glyph mending lesser', count);
	thePlayer.inv.AddAnItem('Glyph mending', count);
	thePlayer.inv.AddAnItem('Glyph mending greater', count);
	thePlayer.inv.AddAnItem('Glyph binding lesser', count);
	thePlayer.inv.AddAnItem('Glyph binding', count);
	thePlayer.inv.AddAnItem('Glyph binding greater', count);
	thePlayer.inv.AddAnItem('Glyph reinforcement lesser', count);
	thePlayer.inv.AddAnItem('Glyph reinforcement', count);
	thePlayer.inv.AddAnItem('Glyph reinforcement greater', count);

	if(!dontOpenUI)
		JC_NoOp();
}

function JC_Cmd_addrepairkits()
{
	thePlayer.inv.AddAnItem('weapon_repair_kit_1',2);
	thePlayer.inv.AddAnItem('weapon_repair_kit_2',2);
	thePlayer.inv.AddAnItem('weapon_repair_kit_3',2);
	thePlayer.inv.AddAnItem('armor_repair_kit_1',2);
	thePlayer.inv.AddAnItem('armor_repair_kit_2',2);
	thePlayer.inv.AddAnItem('armor_repair_kit_3',2);
}

function JC_Cmd_addsets()
{
	thePlayer.inv.AddAnItem('Wolf Boots 1',1);
	thePlayer.inv.AddAnItem('Lynx Boots 1',1);
	thePlayer.inv.AddAnItem('Gryphon Boots 1',1);
	thePlayer.inv.AddAnItem('Bear Boots 1',1);

	thePlayer.inv.AddAnItem('Wolf Pants 1',1);
	thePlayer.inv.AddAnItem('Lynx Pants 1',1);
	thePlayer.inv.AddAnItem('Gryphon Pants 1',1);
	thePlayer.inv.AddAnItem('Bear Pants 1',1);

	thePlayer.inv.AddAnItem('Bear Armor',1);
	thePlayer.inv.AddAnItem('Gryphon Armor',1);
	thePlayer.inv.AddAnItem('Lynx Armor',1);
	thePlayer.inv.AddAnItem('Wolf Armor',1);

	thePlayer.inv.AddAnItem('Wolf Gloves 1',1);
	thePlayer.inv.AddAnItem('Lynx Gloves 1',1);
	thePlayer.inv.AddAnItem('Gryphon Gloves 1',1);
	thePlayer.inv.AddAnItem('Bear Gloves 1',1);

	thePlayer.inv.AddAnItem('Bear School steel sword',1);
	thePlayer.inv.AddAnItem('Gryphon School steel sword',1);
	thePlayer.inv.AddAnItem('Lynx School steel sword',1);
	thePlayer.inv.AddAnItem('Wolf School steel sword',1);

	thePlayer.inv.AddAnItem('Bear School silver sword',1);
	thePlayer.inv.AddAnItem('Gryphon School silver sword',1);
	thePlayer.inv.AddAnItem('Lynx School silver sword',1);
	thePlayer.inv.AddAnItem('Wolf School silver sword',1);
}

function JC_Cmd_addbolts(optional infinite : bool)
{
	var arr : array<SItemUniqueId>;

	if(infinite)
	{
		FactsAdd("debug_fact_inf_bolts");
	}




	thePlayer.inv.AddAnItem('Tracking Bolt',9);
	thePlayer.inv.AddAnItem('Bait Bolt',9);
	thePlayer.inv.AddAnItem('Blunt Bolt',9);
	thePlayer.inv.AddAnItem('Broadhead Bolt',9);
	thePlayer.inv.AddAnItem('Target Point Bolt',9);
	thePlayer.inv.AddAnItem('Split Bolt',9);
	thePlayer.inv.AddAnItem('Explosive Bolt',9);

	thePlayer.inv.AddAnItem('Blunt Bolt Legendary',9);
	thePlayer.inv.AddAnItem('Broadhead Bolt Legendary',9);
	thePlayer.inv.AddAnItem('Target Point Bolt Legendary',9);
	thePlayer.inv.AddAnItem('Split Bolt Legendary',9);
	thePlayer.inv.AddAnItem('Explosive Bolt Legendary',9);
}

function JC_Cmd_adddye()
{
	thePlayer.inv.AddAnItem('Dye Default',10);
	thePlayer.inv.AddAnItem('Dye Black',10);
	thePlayer.inv.AddAnItem('Dye Blue',10);
	thePlayer.inv.AddAnItem('Dye Brown',10);
	thePlayer.inv.AddAnItem('Dye Gray',10);
	thePlayer.inv.AddAnItem('Dye Green',10);
	thePlayer.inv.AddAnItem('Dye Orange',10);
	thePlayer.inv.AddAnItem('Dye Pink',10);
	thePlayer.inv.AddAnItem('Dye Purple',10);
	thePlayer.inv.AddAnItem('Dye Red',10);
	thePlayer.inv.AddAnItem('Dye Turquoise',10);
	thePlayer.inv.AddAnItem('Dye White',10);
	thePlayer.inv.AddAnItem('Dye Yellow',10);

	JC_NoOp();
}

function JC_Cmd_learnallschematics()
{
	GetWitcherPlayer().AddCraftingSchematic('Short sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Short sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('No Mans Land sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('No Mans Land sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Skellige sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School steel sword schematic');
	GetWitcherPlayer().AddCraftingSchematic('Bear School Crossbow schematic');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School Crossbow schematicfting_');
	GetWitcherPlayer().AddCraftingSchematic('Nilfgaardian sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Novigraadan sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('No Mans Land sword 3 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Light Armor 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Skellige sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon School steel sword schematic');
	GetWitcherPlayer().AddCraftingSchematic('Viper Steel sword schematic');
	GetWitcherPlayer().AddCraftingSchematic('No Mans Land sword 4 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Scoiatael sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Novigraadan sword 4 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Nilfgaardian sword 4 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Scoiatael sword 3 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Inquisitor sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Bear School steel sword schematic');
	GetWitcherPlayer().AddCraftingSchematic('Wolf School steel sword schematic');
	GetWitcherPlayer().AddCraftingSchematic('Inquisitor sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Silver sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Silver sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Viper Silver sword schematic');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School silver sword schematic');

	GetWitcherPlayer().AddCraftingSchematic('Boots 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Dwarven sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Boots 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Dwarven sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Boots 3 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gnomish sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Boots 4 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gnomish sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Boots 1 schematic');

	GetWitcherPlayer().AddCraftingSchematic('Pants 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Silver sword 3 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Pants 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon School silver sword schematic');
	GetWitcherPlayer().AddCraftingSchematic('Pants 3 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Silver sword 4 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Pants 4 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Silver sword 6 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Pants 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Silver sword 7 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Pants 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Elven silver sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Pants 3 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Bear School silver sword schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Pants 4 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Elven silver sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Wolf School silver sword schematic');

	GetWitcherPlayer().AddCraftingSchematic('Gloves 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Dwarven silver sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gloves 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Dwarven silver sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gloves 3 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gnomish silver sword 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gloves 4 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gnomish silver sword 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Gloves 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Gloves 2 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Gloves 3 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Heavy Gloves 4 schematic');

	GetWitcherPlayer().AddCraftingSchematic('Lynx Armor schematic');
	GetWitcherPlayer().AddCraftingSchematic('Lynx Boots 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Lynx Gloves 1 schematic');
)JLG",
R"JLG(	GetWitcherPlayer().AddCraftingSchematic('Lynx Pants 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon Armor schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon Boots 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon Gloves 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon Pants 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Bear Armor schematic');
	GetWitcherPlayer().AddCraftingSchematic('Bear Boots 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Bear Gloves 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Bear Pants 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Wolf Armor schematic');
	GetWitcherPlayer().AddCraftingSchematic('Wolf Boots 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Wolf Gloves 1 schematic');
	GetWitcherPlayer().AddCraftingSchematic('Wolf Pants 1 schematic');

	GetWitcherPlayer().AddCraftingSchematic('Witcher Bear Jacket Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Bear Jacket Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Bear Jacket Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Bear Boots Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Bear Pants Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Bear Gloves Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Bear School steel sword Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Bear School steel sword Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Bear School steel sword Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Bear School silver sword Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Bear School silver sword Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Bear School silver sword Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Gryphon Jacket Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Gryphon Jacket Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Gryphon Jacket Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Gryphon Boots Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Gryphon Pants Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Gryphon Gloves Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon School steel sword Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon School steel sword Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon School steel sword Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon School silver sword Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon School silver sword Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Gryphon School silver sword Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Wolf Jacket Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Wolf Jacket Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Wolf Jacket Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Wolf Boots Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Wolf Pants Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Wolf Gloves Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Wolf School steel sword Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Wolf School steel sword Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Wolf School steel sword Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Wolf School silver sword Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Wolf School silver sword Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Wolf School silver sword Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Lynx Jacket Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Lynx Jacket Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Lynx Jacket Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Lynx Boots Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Lynx Pants Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Witcher Lynx Gloves Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School steel sword Upgrade schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School steel sword Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School steel sword Upgrade schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School silver sword Upgrade schematic ');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School silver sword Upgrade schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Lynx School silver sword Upgrade schematic 3');

	GetWitcherPlayer().AddCraftingSchematic('Steel ingot schematic');
	GetWitcherPlayer().AddCraftingSchematic('Dark iron ingot schematic');
	GetWitcherPlayer().AddCraftingSchematic('Meteorite ingot schematic');
	GetWitcherPlayer().AddCraftingSchematic('Dwimeryte ingot schematic');
	GetWitcherPlayer().AddCraftingSchematic('Silver ingot schematic 1a');
	GetWitcherPlayer().AddCraftingSchematic('Silver ingot schematic 2a');
	GetWitcherPlayer().AddCraftingSchematic('Silver ingot schematic 3a');
	GetWitcherPlayer().AddCraftingSchematic('Hardened leather schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Hardened leather schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Hardened leather schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Hardened leather schematic 4');
	GetWitcherPlayer().AddCraftingSchematic('Hardened timber schematic 1h');
	GetWitcherPlayer().AddCraftingSchematic('Draconide leather schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Draconide leather schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Draconide leather schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Draconide leather schematic ');
	GetWitcherPlayer().AddCraftingSchematic('Leather schematic 1');
	GetWitcherPlayer().AddCraftingSchematic('Leather schematic 2');
	GetWitcherPlayer().AddCraftingSchematic('Leather schematic 3');
	GetWitcherPlayer().AddCraftingSchematic('Leather schematic 4');
	GetWitcherPlayer().AddCraftingSchematic('Leather schematic 5');
	GetWitcherPlayer().AddCraftingSchematic('Leather schematic 6');
	GetWitcherPlayer().AddCraftingSchematic('Leather schematic 7');
	GetWitcherPlayer().AddCraftingSchematic('Leather schematic 8');
	GetWitcherPlayer().AddCraftingSchematic('Leather straps schematic');
	GetWitcherPlayer().AddCraftingSchematic('Steel plate schematic');

	GetWitcherPlayer().AddCraftingSchematic('Rune stribog lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune stribog schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune stribog greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune dazhbog lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune dazhbog schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune dazhbog greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune devana lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune devana schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune devana greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune zoria lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune zoria schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune zoria greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune morana lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune morana schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune morana greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune triglav lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune triglav schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune triglav greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune svarog lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune svarog schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune svarog greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune veles lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune veles schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune veles greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune perun lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune perun schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune perun greater schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune elemental lesser schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune elemental schematic');
	GetWitcherPlayer().AddCraftingSchematic('Rune elemental greater schematic');
}

function JC_Cmd_addrecipespotions()
{
	thePlayer.inv.AddAnItem('Recipe for Black Blood 1',1);
	thePlayer.inv.AddAnItem('Recipe for Black Blood 2',1);
	thePlayer.inv.AddAnItem('Recipe for Black Blood 3',1);
	thePlayer.inv.AddAnItem('Recipe for Blizzard 1',1);
	thePlayer.inv.AddAnItem('Recipe for Blizzard 2',1);
	thePlayer.inv.AddAnItem('Recipe for Blizzard 3',1);
	thePlayer.inv.AddAnItem('Recipe for Cat 1',1);
	thePlayer.inv.AddAnItem('Recipe for Cat 2',1);
	thePlayer.inv.AddAnItem('Recipe for Cat 3',1);
	thePlayer.inv.AddAnItem('Recipe for Czart Lure',1);
	thePlayer.inv.AddAnItem('Recipe for Bear Pheromone Potion 1',1);
	thePlayer.inv.AddAnItem('Recipe for Drowner Pheromone Potion 1',1);
	thePlayer.inv.AddAnItem('Recipe for Nekker Pheromone Potion 1',1);
	thePlayer.inv.AddAnItem('Recipe for Full Moon 1',1);
	thePlayer.inv.AddAnItem('Recipe for Full Moon 2',1);
	thePlayer.inv.AddAnItem('Recipe for Full Moon 3',1);
	thePlayer.inv.AddAnItem('Recipe for Golden Oriole 1',1);
	thePlayer.inv.AddAnItem('Recipe for Golden Oriole 2',1);
	thePlayer.inv.AddAnItem('Recipe for Golden Oriole 3',1);
	thePlayer.inv.AddAnItem('Recipe for Killer Whale 1',1);
	thePlayer.inv.AddAnItem('Recipe for Maribor Forest 1',1);
	thePlayer.inv.AddAnItem('Recipe for Maribor Forest 2',1);
	thePlayer.inv.AddAnItem('Recipe for Maribor Forest 3',1);
	thePlayer.inv.AddAnItem('Recipe for Petris Philtre 1',1);
	thePlayer.inv.AddAnItem('Recipe for Petris Philtre 2',1);
	thePlayer.inv.AddAnItem('Recipe for Petris Philtre 3',1);
	thePlayer.inv.AddAnItem('Recipe for Pops Antidote',1);
	thePlayer.inv.AddAnItem('Recipe for Swallow 1',1);
	thePlayer.inv.AddAnItem('Recipe for Swallow 2',1);
	thePlayer.inv.AddAnItem('Recipe for Swallow 3',1);
	thePlayer.inv.AddAnItem('Recipe for Tawny Owl 1',1);
	thePlayer.inv.AddAnItem('Recipe for Tawny Owl 2',1);
	thePlayer.inv.AddAnItem('Recipe for Tawny Owl 3',1);
	thePlayer.inv.AddAnItem('Recipe for Thunderbolt 1',1);
	thePlayer.inv.AddAnItem('Recipe for Thunderbolt 2',1);
	thePlayer.inv.AddAnItem('Recipe for Thunderbolt 3',1);

	JC_NoOp();
}

function JC_Cmd_addrecipespotions2()
{
	thePlayer.inv.AddAnItem('Recipe for Trial Potion 1',1);
	thePlayer.inv.AddAnItem('Recipe for Trial Potion 2',1);
	thePlayer.inv.AddAnItem('Recipe for Trial Potion 3',1);
	thePlayer.inv.AddAnItem('Recipe for White Gull 1',1);
	thePlayer.inv.AddAnItem('Recipe for White Honey 1',1);
	thePlayer.inv.AddAnItem('Recipe for White Honey 2',1);
	thePlayer.inv.AddAnItem('Recipe for White Honey 3',1);
	thePlayer.inv.AddAnItem('Recipe for White Raffard Decoction 1',1);
	thePlayer.inv.AddAnItem('Recipe for White Raffard Decoction 2',1);
	thePlayer.inv.AddAnItem('Recipe for White Raffard Decoction 3',1);
	thePlayer.inv.AddAnItem('Recipe for Dwarven spirit 1',1);
	thePlayer.inv.AddAnItem('Recipe for Alcohest 1',1);
	thePlayer.inv.AddAnItem('Recipe for White gull 1',1);

	JC_NoOp();
}

)JLG",
R"JLG(function JC_Cmd_addrecipesoils()
{
	thePlayer.inv.AddAnItem('Recipe for Beast Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Beast Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Beast Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Cursed Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Cursed Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Cursed Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Hanged Man Venom 1',1);
	thePlayer.inv.AddAnItem('Recipe for Hanged Man Venom 2',1);
	thePlayer.inv.AddAnItem('Recipe for Hanged Man Venom 3',1);
	thePlayer.inv.AddAnItem('Recipe for Hybrid Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Hybrid Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Hybrid Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Insectoid Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Insectoid Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Insectoid Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Magicals Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Magicals Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Magicals Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Necrophage Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Necrophage Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Necrophage Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Specter Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Specter Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Specter Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Vampire Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Vampire Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Vampire Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Ogre Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Ogre Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Ogre Oil 3',1);
	thePlayer.inv.AddAnItem('Recipe for Relic Oil 1',1);
	thePlayer.inv.AddAnItem('Recipe for Relic Oil 2',1);
	thePlayer.inv.AddAnItem('Recipe for Relic Oil 3',1);

	JC_NoOp();
}

function JC_Cmd_addrecipesbombs()
{
	thePlayer.inv.AddAnItem('Recipe for Dancing Star 1',1);
	thePlayer.inv.AddAnItem('Recipe for Dancing Star 2',1);
	thePlayer.inv.AddAnItem('Recipe for Dancing Star 3',1);
	thePlayer.inv.AddAnItem('Recipe for Devils Puffball 1',1);
	thePlayer.inv.AddAnItem('Recipe for Devils Puffball 2',1);
	thePlayer.inv.AddAnItem('Recipe for Devils Puffball 3',1);
	thePlayer.inv.AddAnItem('Recipe for Dimeritum Bomb 1',1);
	thePlayer.inv.AddAnItem('Recipe for Dimeritum Bomb 2',1);
	thePlayer.inv.AddAnItem('Recipe for Dimeritum Bomb 3',1);
	thePlayer.inv.AddAnItem('Recipe for Dragons Dream 1',1);
	thePlayer.inv.AddAnItem('Recipe for Dragons Dream 2',1);
	thePlayer.inv.AddAnItem('Recipe for Dragons Dream 3',1);
	thePlayer.inv.AddAnItem('Recipe for Grapeshot 1',1);
	thePlayer.inv.AddAnItem('Recipe for Grapeshot 2',1);
	thePlayer.inv.AddAnItem('Recipe for Grapeshot 3',1);
	thePlayer.inv.AddAnItem('Recipe for Samum 1',1);
	thePlayer.inv.AddAnItem('Recipe for Samum 2',1);
	thePlayer.inv.AddAnItem('Recipe for Samum 3',1);
	thePlayer.inv.AddAnItem('Recipe for Silver Dust Bomb 1',1);
	thePlayer.inv.AddAnItem('Recipe for Silver Dust Bomb 2',1);
	thePlayer.inv.AddAnItem('Recipe for Silver Dust Bomb 3',1);
	thePlayer.inv.AddAnItem('Recipe for White Frost 1',1);

	JC_NoOp();
}

function JC_Cmd_addmutagenrecipes()
{
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 1');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 2');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 3');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 4');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 5');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 6');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 7');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 8');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 9');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 10');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 11');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 12');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 13');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 14');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 15');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 16');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 17');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 18');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 19');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 20');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 21');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 22');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 23');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 24');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 25');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 26');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 27');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe for Mutagen 28');

	GetWitcherPlayer().AddAlchemyRecipe('Recipe Lesser Mutagen Red to Blue');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Lesser Mutagen Red to Green');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Lesser Mutagen Blue to Red');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Lesser Mutagen Blue to Green');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Lesser Mutagen Green to Red');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Lesser Mutagen Green to Blue');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Mutagen Red to Blue');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Mutagen Red to Green');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Mutagen Blue to Red');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Mutagen Blue to Green');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Mutagen Green to Red');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Mutagen Green to Blue');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Greater Mutagen Red to Blue');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Greater Mutagen Red to Green');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Greater Mutagen Blue to Red');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Greater Mutagen Blue to Green');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Greater Mutagen Green to Red');
	GetWitcherPlayer().AddAlchemyRecipe('Recipe Greater Mutagen Green to Blue');
}

function JC_Cmd_activateAllGlossaryBeastiary()
{
	var manager : CWitcherJournalManager;

	manager = theGame.GetJournalManager();

	activateJournalBestiaryEntryWithAlias("BestiaryElemental", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryGolem", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryIceGolem", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryFireElemental", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryWhMinion", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryDzinn", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryGargoyle", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryWerebear", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryMiscreant", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryWerewolf", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryLycanthrope", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryEndriaga", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryCrabSpider", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryArmoredArachas", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryPoisonousArachas", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryEndriagaTruten", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryEndriagaWorker", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryAlghoul", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryGhoul", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryGreaterRotFiend", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryDrowner", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryFogling", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryGraveHag", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryWaterHag", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryBasilisk", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryCockatrice", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryForktail", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryWyvern", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryNoonwright", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryMoonwright", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryPesta", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryHim", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryWraith", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryWolf", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryBear", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryDog", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryKatakan", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryEkkima", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryHigherVampire", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryCyclop", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryIceGiant", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryNekker", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryIceTroll", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryCaveTroll", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryErynia", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryGriffin", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryHarpy", manager);
	activateJournalBestiaryEntryWithAlias("BestiarySiren", manager);
	activateJournalBestiaryEntryWithAlias("BestiarySuccubus", manager);

	activateJournalBestiaryEntryWithAlias("BestiaryLeshy", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryBies", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryCzart", manager);
	activateJournalBestiaryEntryWithAlias("BestiarySilvan", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryWitches", manager);
	activateJournalBestiaryEntryWithAlias("BestiaryGolding", manager);

}
)JLG"
};

static const wchar_t* const kXmlParts[] = {
LR"JLG(<?xml version="1.0" encoding="UTF-16"?>
<UserConfig>
	<Group id="JustinCheats" displayName="JustinCheats">
		<VisibleVars>
			<Var id="JC_GodMode" displayName="God Mode (no damage taken)" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_OneHitKill" displayName="One-Hit Kills (hostiles)" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_LikeABoss" displayName="Like a Boss (every hit takes 40% of enemy health)" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_AlwaysCrit" displayName="Always Critical Hits" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_NoDebuffs" displayName="Immune to Knockdown / Burning / Poison / Bleeding" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_DmgDealt" displayName="Damage Dealt" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="1x">
						<Entry varId="JC_DmgDealt" value="0"/>
					</Option>
					<Option id="1" displayName="2x">
						<Entry varId="JC_DmgDealt" value="1"/>
					</Option>
					<Option id="2" displayName="3x">
						<Entry varId="JC_DmgDealt" value="2"/>
					</Option>
					<Option id="3" displayName="5x">
						<Entry varId="JC_DmgDealt" value="3"/>
					</Option>
					<Option id="4" displayName="10x">
						<Entry varId="JC_DmgDealt" value="4"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_DmgTaken" displayName="Damage Taken" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="100%">
						<Entry varId="JC_DmgTaken" value="0"/>
					</Option>
					<Option id="1" displayName="75%">
						<Entry varId="JC_DmgTaken" value="1"/>
					</Option>
					<Option id="2" displayName="50%">
						<Entry varId="JC_DmgTaken" value="2"/>
					</Option>
					<Option id="3" displayName="25%">
						<Entry varId="JC_DmgTaken" value="3"/>
					</Option>
					<Option id="4" displayName="150%">
						<Entry varId="JC_DmgTaken" value="4"/>
					</Option>
					<Option id="5" displayName="200%">
						<Entry varId="JC_DmgTaken" value="5"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_InfStamina" displayName="Infinite Stamina" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_InfAdrenaline" displayName="Never Lose Adrenaline" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_InfAir" displayName="Infinite Air Underwater" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_NoToxicity" displayName="No Toxicity" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_NoFallDamage" displayName="No Fall Damage" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_MeditateAnywhere" displayName="Meditate Near Enemies" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_AllSkillSlots" displayName="All Skill Slots Unlocked" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_InfConsumables" displayName="Infinite Potions / Bombs / Decoctions" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_InfBolts" displayName="Infinite Crossbow Bolts" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_InfOil" displayName="Infinite Oil Charges" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_NoDurability" displayName="No Durability Loss" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_Weightless" displayName="Weightless Inventory" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_FreeMoney" displayName="Crowns Never Spent" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_InfHorseStamina" displayName="Infinite Horse Stamina" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_HorseNoPanic" displayName="Horse Never Panics" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_BoatGod" displayName="Indestructible Boat" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_FTAnywhere" displayName="Fast Travel From Anywhere" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_AlwaysWinGwent" displayName="Always Win Gwent (forfeit with Esc = instant win)" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_XPMult" displayName="XP Multiplier" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="1x">
						<Entry varId="JC_XPMult" value="0"/>
					</Option>
					<Option id="1" displayName="2x">
						<Entry varId="JC_XPMult" value="1"/>
					</Option>
					<Option id="2" displayName="3x">
						<Entry varId="JC_XPMult" value="2"/>
					</Option>
					<Option id="3" displayName="5x">
						<Entry varId="JC_XPMult" value="3"/>
					</Option>
					<Option id="4" displayName="10x">
						<Entry varId="JC_XPMult" value="4"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_GameSpeed" displayName="Game Speed" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="100%">
						<Entry varId="JC_GameSpeed" value="0"/>
					</Option>
					<Option id="1" displayName="75%">
						<Entry varId="JC_GameSpeed" value="1"/>
					</Option>
					<Option id="2" displayName="50%">
						<Entry varId="JC_GameSpeed" value="2"/>
					</Option>
					<Option id="3" displayName="25%">
						<Entry varId="JC_GameSpeed" value="3"/>
					</Option>
					<Option id="4" displayName="150%">
						<Entry varId="JC_GameSpeed" value="4"/>
					</Option>
					<Option id="5" displayName="200%">
						<Entry varId="JC_GameSpeed" value="5"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_GeraltSpeed" displayName="Geralt Speed" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="100%">
						<Entry varId="JC_GeraltSpeed" value="0"/>
					</Option>
					<Option id="1" displayName="125%">
						<Entry varId="JC_GeraltSpeed" value="1"/>
					</Option>
)JLG",
LR"JLG(					<Option id="2" displayName="150%">
						<Entry varId="JC_GeraltSpeed" value="2"/>
					</Option>
					<Option id="3" displayName="200%">
						<Entry varId="JC_GeraltSpeed" value="3"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_ActHeal" displayName="[Action] Full Heal + Clear Toxicity" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActAdrenaline" displayName="[Action] Fill Adrenaline" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActCleanse" displayName="[Action] Remove Negative Effects" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActMoney" displayName="[Action] Add Crowns" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="Off">
						<Entry varId="JC_ActMoney" value="0"/>
					</Option>
					<Option id="1" displayName="1,000">
						<Entry varId="JC_ActMoney" value="1"/>
					</Option>
					<Option id="2" displayName="10,000">
						<Entry varId="JC_ActMoney" value="2"/>
					</Option>
					<Option id="3" displayName="100,000">
						<Entry varId="JC_ActMoney" value="3"/>
					</Option>
					<Option id="4" displayName="1,000,000">
						<Entry varId="JC_ActMoney" value="4"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_ActLevel" displayName="[Action] Level Up" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="Off">
						<Entry varId="JC_ActLevel" value="0"/>
					</Option>
					<Option id="1" displayName="+1">
						<Entry varId="JC_ActLevel" value="1"/>
					</Option>
					<Option id="2" displayName="+5">
						<Entry varId="JC_ActLevel" value="2"/>
					</Option>
					<Option id="3" displayName="+10">
						<Entry varId="JC_ActLevel" value="3"/>
					</Option>
					<Option id="4" displayName="Max Level">
						<Entry varId="JC_ActLevel" value="4"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_ActSkillPts" displayName="[Action] Add Skill Points" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="Off">
						<Entry varId="JC_ActSkillPts" value="0"/>
					</Option>
					<Option id="1" displayName="+1">
						<Entry varId="JC_ActSkillPts" value="1"/>
					</Option>
					<Option id="2" displayName="+5">
						<Entry varId="JC_ActSkillPts" value="2"/>
					</Option>
					<Option id="3" displayName="+10">
						<Entry varId="JC_ActSkillPts" value="3"/>
					</Option>
					<Option id="4" displayName="+50">
						<Entry varId="JC_ActSkillPts" value="4"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_ActGive" displayName="[Action] Give Items" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="Off">
						<Entry varId="JC_ActGive" value="0"/>
					</Option>
					<Option id="1" displayName="Crafting Materials">
						<Entry varId="JC_ActGive" value="1"/>
					</Option>
					<Option id="2" displayName="Alchemy Ingredients">
						<Entry varId="JC_ActGive" value="2"/>
					</Option>
					<Option id="3" displayName="Potions, Oils &amp; Bombs">
						<Entry varId="JC_ActGive" value="3"/>
					</Option>
					<Option id="4" displayName="Runes &amp; Glyphs">
						<Entry varId="JC_ActGive" value="4"/>
					</Option>
					<Option id="5" displayName="Repair Kits">
						<Entry varId="JC_ActGive" value="5"/>
					</Option>
					<Option id="6" displayName="Witcher Gear Sets">
						<Entry varId="JC_ActGive" value="6"/>
					</Option>
					<Option id="7" displayName="Crossbow Bolts">
						<Entry varId="JC_ActGive" value="7"/>
					</Option>
					<Option id="8" displayName="All Gwent Cards">
						<Entry varId="JC_ActGive" value="8"/>
					</Option>
					<Option id="9" displayName="Dyes">
						<Entry varId="JC_ActGive" value="9"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_ActUnlock" displayName="[Action] Unlock" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="Off">
						<Entry varId="JC_ActUnlock" value="0"/>
					</Option>
					<Option id="1" displayName="All Crafting Diagrams">
						<Entry varId="JC_ActUnlock" value="1"/>
					</Option>
					<Option id="2" displayName="All Alchemy Recipes">
						<Entry varId="JC_ActUnlock" value="2"/>
					</Option>
					<Option id="3" displayName="All Mutations (Blood and Wine)">
						<Entry varId="JC_ActUnlock" value="3"/>
					</Option>
					<Option id="4" displayName="All Fast Travel Points">
						<Entry varId="JC_ActUnlock" value="4"/>
					</Option>
					<Option id="5" displayName="Complete Bestiary">
						<Entry varId="JC_ActUnlock" value="5"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_ActRepair" displayName="[Action] Repair All Items" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActRefill" displayName="[Action] Refill Potions / Bombs" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActKillAll" displayName="[Action] Kill Hostiles Within 30m" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActKillTarget" displayName="[Action] Kill Locked-On Target" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActKnockdown" displayName="[Action] Knock Down Enemies Within 30m" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActCalmGuards" displayName="[Action] Calm the Guards" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActTeleport" displayName="[Action] Teleport to Your Map Pin" displayType="TOGGLE" tags="nonLocalizedName"/>
			<Var id="JC_ActTime" displayName="[Action] Set Time of Day" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="Off">
						<Entry varId="JC_ActTime" value="0"/>
					</Option>
					<Option id="1" displayName="Dawn (6:00)">
						<Entry varId="JC_ActTime" value="1"/>
)JLG",
LR"JLG(					</Option>
					<Option id="2" displayName="Noon (12:00)">
						<Entry varId="JC_ActTime" value="2"/>
					</Option>
					<Option id="3" displayName="Dusk (19:00)">
						<Entry varId="JC_ActTime" value="3"/>
					</Option>
					<Option id="4" displayName="Midnight (0:00)">
						<Entry varId="JC_ActTime" value="4"/>
					</Option>
				</OptionsArray>
			</Var>
			<Var id="JC_ActWeather" displayName="[Action] Set Weather" displayType="OPTIONS" tags="nonLocalizedName;customNames;nonLocalized">
				<OptionsArray>
					<Option id="0" displayName="Off">
						<Entry varId="JC_ActWeather" value="0"/>
					</Option>
					<Option id="1" displayName="Clear">
						<Entry varId="JC_ActWeather" value="1"/>
					</Option>
					<Option id="2" displayName="Light Clouds">
						<Entry varId="JC_ActWeather" value="2"/>
					</Option>
					<Option id="3" displayName="Heavy Clouds">
						<Entry varId="JC_ActWeather" value="3"/>
					</Option>
					<Option id="4" displayName="Fog">
						<Entry varId="JC_ActWeather" value="4"/>
					</Option>
					<Option id="5" displayName="Light Rain">
						<Entry varId="JC_ActWeather" value="5"/>
					</Option>
					<Option id="6" displayName="Storm">
						<Entry varId="JC_ActWeather" value="6"/>
					</Option>
					<Option id="7" displayName="Snow">
						<Entry varId="JC_ActWeather" value="7"/>
					</Option>
				</OptionsArray>
			</Var>
		</VisibleVars>
	</Group>
</UserConfig>
)JLG"
};

// Every cheat switched off - written into the game settings on first install
static const wchar_t* kDefaultSettings = L"JC_GodMode=false\r\nJC_OneHitKill=false\r\nJC_LikeABoss=false\r\nJC_AlwaysCrit=false\r\nJC_NoDebuffs=false\r\nJC_DmgDealt=0\r\nJC_DmgTaken=0\r\nJC_InfStamina=false\r\nJC_InfAdrenaline=false\r\nJC_InfAir=false\r\nJC_NoToxicity=false\r\nJC_NoFallDamage=false\r\nJC_MeditateAnywhere=false\r\nJC_AllSkillSlots=false\r\nJC_InfConsumables=false\r\nJC_InfBolts=false\r\nJC_InfOil=false\r\nJC_NoDurability=false\r\nJC_Weightless=false\r\nJC_FreeMoney=false\r\nJC_InfHorseStamina=false\r\nJC_HorseNoPanic=false\r\nJC_BoatGod=false\r\nJC_FTAnywhere=false\r\nJC_AlwaysWinGwent=false\r\nJC_XPMult=0\r\nJC_GameSpeed=0\r\nJC_GeraltSpeed=0\r\nJC_ActHeal=false\r\nJC_ActAdrenaline=false\r\nJC_ActCleanse=false\r\nJC_ActMoney=0\r\nJC_ActLevel=0\r\nJC_ActSkillPts=0\r\nJC_ActGive=0\r\nJC_ActUnlock=0\r\nJC_ActRepair=false\r\nJC_ActRefill=false\r\nJC_ActKillAll=false\r\nJC_ActKillTarget=false\r\nJC_ActKnockdown=false\r\nJC_ActCalmGuards=false\r\nJC_ActTeleport=false\r\nJC_ActTime=0\r\nJC_ActWeather=0";

static const wchar_t* kVersionText = L"v1.0  \u2022  45 cheats";

//=====================================================================
// Mod layout
//=====================================================================

static const wchar_t* kModFolder = L"modJustinCheats";
static const wchar_t* kXmlName   = L"JustinCheats.xml";
static const wchar_t* kListLine  = L"JustinCheats.xml;";
static const wchar_t* kMenuRel   = L"bin\\config\\r4game\\user_config_matrix\\pc";
static const wchar_t* kScriptRel = L"content\\scripts\\local\\JustinCheats.ws";

//=====================================================================
// Small utilities
//=====================================================================

static std::wstring Utf8ToWide(const std::string& s)
{
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}

static std::string WideToUtf8(const std::wstring& w)
{
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

static bool ReadAllBytes(const fs::path& p, std::string& out)
{
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}

static DWORD gLastIoError = 0;

static bool WriteAllBytes(const fs::path& p, const std::string& data)
{
    gLastIoError = 0;
    DWORD attr = GetFileAttributesW(p.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY))
        SetFileAttributesW(p.c_str(), attr & ~FILE_ATTRIBUTE_READONLY);

    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) { gLastIoError = GetLastError(); return false; }

    DWORD written = 0;
    BOOL ok = data.empty() ? TRUE : WriteFile(h, data.data(), (DWORD)data.size(), &written, nullptr);
    if (!ok || written != data.size()) gLastIoError = ok ? ERROR_WRITE_FAULT : GetLastError();
    CloseHandle(h);
    return gLastIoError == 0;
}

static std::wstring IoErrorText(DWORD e)
{
    switch (e)
    {
    case ERROR_ACCESS_DENIED:      return L"access denied (5)";
    case ERROR_SHARING_VIOLATION:  return L"file is open in another program (32)";
    case ERROR_LOCK_VIOLATION:     return L"file is locked (33)";
    case ERROR_WRITE_PROTECT:      return L"drive is write-protected (19)";
    case ERROR_DISK_FULL:          return L"disk is full (112)";
    case ERROR_PATH_NOT_FOUND:     return L"folder not found (3)";
    default:                       return L"Windows error " + std::to_wstring(e);
    }
}

static std::wstring RegStr(HKEY root, const std::wstring& sub, const wchar_t* name)
{
    wchar_t buf[2048];
    DWORD cb = sizeof(buf);
    if (RegGetValueW(root, sub.c_str(), name, RRF_RT_REG_SZ, nullptr, buf, &cb) == ERROR_SUCCESS)
        return buf;
    return L"";
}

static std::string UnescapeBackslashes(const std::string& s)
{
    std::string u;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == '\\') { u += '\\'; ++i; }
        else u += s[i];
    }
    return u;
}

static std::wstring Trim(const std::wstring& s)
{
    size_t a = s.find_first_not_of(L" \t\r\n");
    if (a == std::wstring::npos) return L"";
    size_t b = s.find_last_not_of(L" \t\r\n");
    return s.substr(a, b - a + 1);
}

static std::vector<std::wstring> SplitLines(const std::wstring& t)
{
    std::vector<std::wstring> v;
    size_t st = 0;
    for (size_t i = 0; i <= t.size(); ++i)
    {
        if (i == t.size() || t[i] == L'\n')
        {
            std::wstring l = t.substr(st, i - st);
            if (!l.empty() && l.back() == L'\r') l.pop_back();
            v.push_back(l);
            st = i + 1;
        }
    }
    return v;
}

static bool IsElevated()
{
    bool elevated = false;
    HANDLE tok = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok))
    {
        TOKEN_ELEVATION te{};
        DWORD sz = 0;
        if (GetTokenInformation(tok, TokenElevation, &te, sizeof(te), &sz)) elevated = te.TokenIsElevated != 0;
        CloseHandle(tok);
    }
    return elevated;
}

// Returns true if an elevated copy was started (this copy should exit).
static bool RelaunchElevated()
{
    wchar_t exe[MAX_PATH * 2];
    if (!GetModuleFileNameW(nullptr, exe, (DWORD)std::size(exe))) return false;
    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.lpVerb = L"runas";
    sei.lpFile = exe;
    sei.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&sei) != FALSE;
}

//=====================================================================
// Install log  (saved to Desktop\jliggs_install_log.txt)
//=====================================================================

static const wchar_t* kInstallerVersion = L"1.0";
static std::wstring gLog;

static void Log(const std::wstring& s)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t ts[32];
    std::swprintf(ts, 32, L"[%02u:%02u:%02u] ", (unsigned)st.wHour, (unsigned)st.wMinute, (unsigned)st.wSecond);
    gLog += ts;
    gLog += s;
    gLog += L"\r\n";
}

static fs::path KnownFolder(REFKNOWNFOLDERID id)
{
    PWSTR p = nullptr;
    fs::path out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)))
    {
        out = p;
        CoTaskMemFree(p);
    }
    return out;
}

static fs::path LogPath()
{
    fs::path d = KnownFolder(FOLDERID_Desktop);
    if (d.empty()) d = KnownFolder(FOLDERID_Documents);
    return d / L"jliggs_install_log.txt";
}

static bool SaveLog()
{
    std::string b("\xEF\xBB\xBF", 3);
    b += WideToUtf8(gLog);
    std::ofstream f(LogPath(), std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(b.data(), (std::streamsize)b.size());
    return (bool)f;
}

static bool CopyToClipboard(HWND owner, const std::wstring& text)
{
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, bytes);
    bool ok = false;
    if (h)
    {
        void* p = GlobalLock(h);
        if (p)
        {
            memcpy(p, text.c_str(), bytes);
            GlobalUnlock(h);
            ok = SetClipboardData(CF_UNICODETEXT, h) != nullptr;
        }
        if (!ok) GlobalFree(h);
    }
    CloseClipboard();
    return ok;
}

static std::wstring FileVersionString(const fs::path& p)
{
    DWORD handle = 0;
    DWORD sz = GetFileVersionInfoSizeW(p.c_str(), &handle);
    if (!sz) return L"unknown";
    std::vector<BYTE> buf(sz);
    if (!GetFileVersionInfoW(p.c_str(), 0, sz, buf.data())) return L"unknown";
    VS_FIXEDFILEINFO* fi = nullptr;
    UINT len = 0;
    if (!VerQueryValueW(buf.data(), L"\\", reinterpret_cast<void**>(&fi), &len) || !fi) return L"unknown";
    return std::to_wstring(HIWORD(fi->dwFileVersionMS)) + L"." + std::to_wstring(LOWORD(fi->dwFileVersionMS)) + L"." +
           std::to_wstring(HIWORD(fi->dwFileVersionLS)) + L"." + std::to_wstring(LOWORD(fi->dwFileVersionLS));
}

static std::wstring WindowsVersionString()
{
    typedef LONG(WINAPI* RtlGetVersionFn)(PRTL_OSVERSIONINFOW);
    auto fn = reinterpret_cast<RtlGetVersionFn>(reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion")));
    RTL_OSVERSIONINFOW vi{};
    vi.dwOSVersionInfoSize = sizeof(vi);
    if (!fn || fn(&vi) != 0) return L"unknown";
    return std::to_wstring(vi.dwMajorVersion) + L"." + std::to_wstring(vi.dwMinorVersion) + L" build " + std::to_wstring(vi.dwBuildNumber);
}

//=====================================================================
// Read-only safe file operations
//=====================================================================

static void ClearReadOnly(const fs::path& p)
{
    DWORD a = GetFileAttributesW(p.c_str());
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_READONLY))
        SetFileAttributesW(p.c_str(), a & ~FILE_ATTRIBUTE_READONLY);
}

static void ClearReadOnlyTree(const fs::path& dir)
{
    std::error_code ec;
    if (!fs::exists(dir, ec)) return;
    ClearReadOnly(dir);
    for (fs::recursive_directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
        ClearReadOnly(it->path());
}

static bool RemoveTree(const fs::path& dir)
{
    std::error_code ec;
    if (!fs::exists(dir, ec)) return true;
    ClearReadOnlyTree(dir);
    fs::remove_all(dir, ec);
    return !ec;
}

static bool RemoveFileSafe(const fs::path& p)
{
    std::error_code ec;
    if (!fs::exists(p, ec)) return true;
    ClearReadOnly(p);
    fs::remove(p, ec);
    return !ec;
}

//=====================================================================
// Launching through the right store
//=====================================================================

static bool OpenUnelevated(const std::wstring& target)
{
    // Explorer opens files/URLs as the normal user, not as admin.
    std::wstring args = L"\"" + target + L"\"";
    return (INT_PTR)ShellExecuteW(nullptr, L"open", L"explorer.exe", args.c_str(), nullptr, SW_SHOWNORMAL) > 32;
}

//=====================================================================
// Game detection
//=====================================================================

static std::wstring Lower(std::wstring s)
{
    for (auto& ch : s) ch = (wchar_t)towlower(ch);
    return s;
}

static bool ContainsI(const std::wstring& hay, const std::wstring& needle)
{
    return Lower(hay).find(Lower(needle)) != std::wstring::npos;
}

static bool FileExists(const fs::path& p)
{
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

static bool DirExists(const fs::path& p)
{
    std::error_code ec;
    return fs::is_directory(p, ec);
}

// A real Witcher 3 install has the menu config folder, the content folder
// and at least one witcher3.exe.
static bool IsGameDir(const fs::path& p)
{
    if (p.empty()) return false;
    if (!DirExists(p / kMenuRel)) return false;
    if (!DirExists(p / L"content")) return false;
    return FileExists(p / L"bin\\x64_dx12\\witcher3.exe") || FileExists(p / L"bin\\x64\\witcher3.exe");
}

// Microsoft Store / Game Pass installs live in WindowsApps, which is locked.
static bool IsLockedStoreInstall(const fs::path& p)
{
    return ContainsI(p.wstring(), L"\\WindowsApps\\");
}

static fs::path Canon(const fs::path& p)
{
    std::error_code ec;
    fs::path c = fs::weakly_canonical(p, ec);
    return ec ? p : c;
}

static void AddUnique(std::vector<fs::path>& list, const fs::path& p)
{
    if (p.empty() || !IsGameDir(p)) return;
    fs::path c = Canon(p);
    std::wstring key = Lower(c.wstring());
    for (auto& e : list)
        if (Lower(e.wstring()) == key) return;
    list.push_back(c);
}

static const wchar_t* kKnownFolderNames[] = {
    L"The Witcher 3", L"The Witcher 3 Wild Hunt", L"The Witcher 3 Wild Hunt GOTY",
    L"The Witcher 3 - Wild Hunt", L"The Witcher 3 Wild Hunt Complete Edition",
    L"TheWitcher3", L"Witcher 3", L"Witcher3"
};

// Accepts whatever the user points at: the game folder, any folder inside it,
// witcher3.exe itself, the folder above it, a Steam library, a drive...
static fs::path ResolveGameDir(fs::path p)
{
    if (p.empty()) return {};
    std::error_code ec;

    if (fs::is_regular_file(p, ec)) p = p.parent_path();

    // 1) the folder itself or any parent (picked bin, bin\x64, content...)
    fs::path walk = p;
    for (int i = 0; i < 6 && !walk.empty(); ++i)
    {
        if (IsGameDir(walk)) return Canon(walk);
        fs::path parent = walk.parent_path();
        if (parent == walk) break;
        walk = parent;
    }

    // 2) a known child name (picked "common", "GOG Games", "Games"...)
    for (auto n : kKnownFolderNames)
        if (IsGameDir(p / n)) return Canon(p / n);
    for (auto n : kKnownFolderNames)
        if (IsGameDir(p / L"steamapps\\common" / n)) return Canon(p / L"steamapps\\common" / n);
    for (auto n : kKnownFolderNames)
        if (IsGameDir(p / L"common" / n)) return Canon(p / L"common" / n);

    // 3) short search downwards (up to 4 levels)
    struct Item { fs::path dir; int depth; };
    std::vector<Item> stack{ { p, 0 } };
    int visited = 0;
    while (!stack.empty() && visited < 20000)
    {
        Item it = stack.back();
        stack.pop_back();
        ++visited;
        if (IsGameDir(it.dir)) return Canon(it.dir);
        if (it.depth >= 4) continue;

        for (fs::directory_iterator d(it.dir, fs::directory_options::skip_permission_denied, ec), end; !ec && d != end; d.increment(ec))
        {
            std::error_code ec2;
            if (!d->is_directory(ec2) || d->is_symlink(ec2)) continue;
            stack.push_back({ d->path(), it.depth + 1 });
        }
        ec.clear();
    }
    return {};
}

static fs::path RunningGameDir()
{
    fs::path result;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (s == INVALID_HANDLE_VALUE) return result;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(s, &pe))
    {
        do
        {
            if (_wcsicmp(pe.szExeFile, L"witcher3.exe") != 0) continue;
            HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            if (!h) continue;
            wchar_t buf[MAX_PATH * 2];
            DWORD n = (DWORD)std::size(buf);
            if (QueryFullProcessImageNameW(h, 0, buf, &n))
                result = ResolveGameDir(fs::path(buf));
            CloseHandle(h);
            if (!result.empty()) break;
        } while (Process32NextW(s, &pe));
    }
    CloseHandle(s);
    return result;
}

static std::string AcfValue(const std::string& text, const char* key)
{
    std::string k = std::string("\"") + key + "\"";
    size_t p = text.find(k);
    if (p == std::string::npos) return "";
    size_t a = text.find('"', p + k.size());
    if (a == std::string::npos) return "";
    size_t b = text.find('"', a + 1);
    if (b == std::string::npos) return "";
    return UnescapeBackslashes(text.substr(a + 1, b - a - 1));
}

static void AddSteamCandidates(std::vector<fs::path>& out)
{
    std::vector<fs::path> roots;
    auto addRoot = [&](std::wstring r)
    {
        if (r.empty()) return;
        std::replace(r.begin(), r.end(), L'/', L'\\');
        roots.push_back(r);
    };
    addRoot(RegStr(HKEY_LOCAL_MACHINE, L"SOFTWARE\\WOW6432Node\\Valve\\Steam", L"InstallPath"));
    addRoot(RegStr(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Valve\\Steam", L"InstallPath"));
    addRoot(RegStr(HKEY_CURRENT_USER, L"SOFTWARE\\Valve\\Steam", L"SteamPath"));

    std::vector<fs::path> libs;
    for (auto& r : roots)
    {
        libs.push_back(r);
        std::string vdf;
        if (!ReadAllBytes(r / L"steamapps\\libraryfolders.vdf", vdf)) continue;
        size_t pos = 0;
        while ((pos = vdf.find("\"path\"", pos)) != std::string::npos)
        {
            pos += 6;
            size_t a = vdf.find('"', pos);
            if (a == std::string::npos) break;
            size_t b = vdf.find('"', a + 1);
            if (b == std::string::npos) break;
            libs.push_back(fs::path(Utf8ToWide(UnescapeBackslashes(vdf.substr(a + 1, b - a - 1)))));
            pos = b + 1;
        }
    }

    for (auto& lib : libs)
    {
        // appmanifest knows the real folder name, even if it was renamed
        std::string acf;
        if (ReadAllBytes(lib / L"steamapps\\appmanifest_292030.acf", acf))
        {
            std::string dir = AcfValue(acf, "installdir");
            if (!dir.empty()) AddUnique(out, lib / L"steamapps\\common" / Utf8ToWide(dir));
        }
        AddUnique(out, lib / L"steamapps\\common\\The Witcher 3");
    }
}

static void AddUninstallCandidates(std::vector<fs::path>& out, HKEY root, REGSAM view)
{
    HKEY h;
    if (RegOpenKeyExW(root, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall", 0, KEY_READ | view, &h) != ERROR_SUCCESS)
        return;

    wchar_t name[512];
    for (DWORD i = 0; ; ++i)
    {
        DWORD len = (DWORD)std::size(name);
        if (RegEnumKeyExW(h, i, name, &len, nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) break;

        wchar_t disp[512]; DWORD cb = sizeof(disp);
        if (RegGetValueW(h, name, L"DisplayName", RRF_RT_REG_SZ | (view == KEY_WOW64_32KEY ? RRF_SUBKEY_WOW6432KEY : RRF_SUBKEY_WOW6464KEY), nullptr, disp, &cb) != ERROR_SUCCESS)
            continue;
        if (!ContainsI(disp, L"Witcher 3")) continue;

        wchar_t loc[1024]; cb = sizeof(loc);
        if (RegGetValueW(h, name, L"InstallLocation", RRF_RT_REG_SZ | (view == KEY_WOW64_32KEY ? RRF_SUBKEY_WOW6432KEY : RRF_SUBKEY_WOW6464KEY), nullptr, loc, &cb) == ERROR_SUCCESS)
            AddUnique(out, ResolveGameDir(fs::path(loc)));
    }
    RegCloseKey(h);
}

static void AddGogCandidates(std::vector<fs::path>& out)
{
    const wchar_t* ids[] = { L"1207664663", L"1495134320", L"1207664643", L"1640424747" };
    const wchar_t* roots[] = { L"SOFTWARE\\WOW6432Node\\GOG.com\\Games\\", L"SOFTWARE\\GOG.com\\Games\\" };
    for (auto id : ids)
        for (auto root : roots)
        {
            std::wstring p = RegStr(HKEY_LOCAL_MACHINE, std::wstring(root) + id, L"path");
            if (!p.empty()) AddUnique(out, p);
        }
}

static void AddEpicCandidates(std::vector<fs::path>& out)
{
    std::error_code ec;
    wchar_t progData[MAX_PATH] = L"C:\\ProgramData";
    GetEnvironmentVariableW(L"ProgramData", progData, MAX_PATH);
    fs::path manifests = fs::path(progData) / L"Epic\\EpicGamesLauncher\\Data\\Manifests";
    if (!DirExists(manifests)) return;

    for (fs::directory_iterator d(manifests, ec), end; !ec && d != end; d.increment(ec))
    {
        if (d->path().extension() != L".item") continue;
        std::string j;
        if (!ReadAllBytes(d->path(), j)) continue;
        if (j.find("Witcher 3") == std::string::npos && j.find("Witcher3") == std::string::npos) continue;
        size_t k = j.find("\"InstallLocation\"");
        if (k == std::string::npos) continue;
        size_t colon = j.find(':', k);
        size_t a = j.find('"', colon + 1);
        size_t b = (a == std::string::npos) ? a : j.find('"', a + 1);
        if (a == std::string::npos || b == std::string::npos) continue;
        AddUnique(out, fs::path(Utf8ToWide(UnescapeBackslashes(j.substr(a + 1, b - a - 1)))));
    }
}

static void AddCommonFolderCandidates(std::vector<fs::path>& out)
{
    const wchar_t* bases[] = {
        L"Program Files (x86)\\Steam\\steamapps\\common", L"Program Files\\Steam\\steamapps\\common",
        L"SteamLibrary\\steamapps\\common", L"Steam\\steamapps\\common", L"Games\\Steam\\steamapps\\common",
        L"Games\\SteamLibrary\\steamapps\\common",
        L"GOG Games", L"Games\\GOG Games", L"Program Files (x86)\\GOG Galaxy\\Games", L"Program Files\\GOG Galaxy\\Games",
        L"Program Files\\Epic Games", L"Epic Games", L"Games\\Epic Games",
        L"Games", L"XboxGames", L""
    };

    DWORD drives = GetLogicalDrives();
    for (int i = 0; i < 26; ++i)
    {
        if (!(drives & (1u << i))) continue;
        std::wstring d; d += wchar_t(L'A' + i); d += L":\\";
        if (GetDriveTypeW(d.c_str()) != DRIVE_FIXED) continue;
        for (auto b : bases)
            for (auto n : kKnownFolderNames)
                AddUnique(out, fs::path(d) / b / n);
    }
}

// Everything we can find quickly, best match first.
static std::vector<fs::path> FindAllGameDirs()
{
    std::vector<fs::path> out;
    AddUnique(out, RunningGameDir());
    AddSteamCandidates(out);
    AddGogCandidates(out);
    AddEpicCandidates(out);
    AddUninstallCandidates(out, HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY);
    AddUninstallCandidates(out, HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY);
    AddUninstallCandidates(out, HKEY_CURRENT_USER, 0);
    AddCommonFolderCandidates(out);

    // drop locked store installs
    out.erase(std::remove_if(out.begin(), out.end(), IsLockedStoreInstall), out.end());

    // best first: next-gen, then most recently updated exe
    auto score = [](const fs::path& p) -> long long
    {
        std::error_code ec;
        long long s = 0;
        fs::path exe = p / L"bin\\x64_dx12\\witcher3.exe";
        if (FileExists(exe)) s += (1LL << 60);
        else exe = p / L"bin\\x64\\witcher3.exe";
        auto t = fs::last_write_time(exe, ec);
        if (!ec) s += (long long)(t.time_since_epoch().count() >> 8);
        return s;
    };
    std::stable_sort(out.begin(), out.end(), [&](const fs::path& a, const fs::path& b) { return score(a) > score(b); });
    return out;
}

static bool IsGameRunning()
{
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (s == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    bool found = false;
    if (Process32FirstW(s, &pe))
    {
        do
        {
            if (_wcsicmp(pe.szExeFile, L"witcher3.exe") == 0) { found = true; break; }
        } while (Process32NextW(s, &pe));
    }
    CloseHandle(s);
    return found;
}

static fs::path GameExe(const fs::path& game)
{
    if (FileExists(game / L"bin\\x64_dx12\\witcher3.exe")) return game / L"bin\\x64_dx12\\witcher3.exe";
    if (FileExists(game / L"bin\\x64\\witcher3.exe")) return game / L"bin\\x64\\witcher3.exe";
    return {};
}

static bool IsNextGen(const fs::path& game)
{
    return FileExists(game / L"bin\\x64_dx12\\witcher3.exe");
}

static bool IsModInstalled(const fs::path& game)
{
    return FileExists(game / L"Mods" / kModFolder / kScriptRel);
}

//=====================================================================
// Deep drive scan (background thread) - used when the quick search fails
//=====================================================================

#define WM_APP_SCANDONE (WM_APP + 1)

struct DriveScan
{
    std::thread th;
    std::atomic<bool> cancel{ false };
    std::atomic<bool> running{ false };
    std::mutex m;
    std::wstring current;
    fs::path found;
};

static DriveScan gScan;

static bool SkipDirName(const std::wstring& n)
{
    static const wchar_t* skip[] = {
        L"windows", L"$recycle.bin", L"system volume information", L"$windows.~bt", L"$windows.~ws",
        L"windowsapps", L"appdata", L"programdata", L"recovery", L"perflogs", L"msocache",
        L"node_modules", L".git", L".vs", L"winsxs", L"drivers", L"config.msi", L"intel", L"amd", L"nvidia",
        L"microsoft", L"windows defender", L"windows kits", L"microsoft sdks", L"common files",
        L"documents and settings", L"$sysreset", L"onedrivetemp"
    };
    std::wstring l = Lower(n);
    for (auto s : skip) if (l == s) return true;
    return !l.empty() && l[0] == L'.';
}

static void DriveScanThread(HWND notify)
{
    std::vector<std::wstring> drives;
    DWORD mask = GetLogicalDrives();
    for (int i = 0; i < 26; ++i)
    {
        if (!(mask & (1u << i))) continue;
        std::wstring d; d += wchar_t(L'A' + i); d += L":\\";
        if (GetDriveTypeW(d.c_str()) == DRIVE_FIXED) drives.push_back(d);
    }

    fs::path hit;
    for (auto& drive : drives)
    {
        struct Item { fs::path dir; int depth; };
        std::vector<Item> stack{ { fs::path(drive), 0 } };

        while (!stack.empty() && hit.empty() && !gScan.cancel)
        {
            Item it = stack.back();
            stack.pop_back();

            {
                std::lock_guard<std::mutex> lk(gScan.m);
                gScan.current = it.dir.wstring();
            }

            if (it.depth > 0 && IsGameDir(it.dir) && !IsLockedStoreInstall(it.dir)) { hit = it.dir; break; }
            if (it.depth >= 6) continue;

            std::error_code ec;
            std::vector<fs::path> kids;
            for (fs::directory_iterator d(it.dir, fs::directory_options::skip_permission_denied, ec), end; !ec && d != end; d.increment(ec))
            {
                std::error_code ec2;
                if (!d->is_directory(ec2) || d->is_symlink(ec2)) continue;
                DWORD attr = GetFileAttributesW(d->path().c_str());
                if (attr != INVALID_FILE_ATTRIBUTES && (attr & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_SYSTEM))) continue;
                if (SkipDirName(d->path().filename().wstring())) continue;
                kids.push_back(d->path());
            }

            // look at likely folders first
            std::stable_sort(kids.begin(), kids.end(), [](const fs::path& a, const fs::path& b)
            {
                auto likely = [](const fs::path& p)
                {
                    std::wstring n = Lower(p.filename().wstring());
                    return n.find(L"witcher") != std::wstring::npos || n.find(L"steam") != std::wstring::npos ||
                           n.find(L"game") != std::wstring::npos || n.find(L"gog") != std::wstring::npos ||
                           n.find(L"epic") != std::wstring::npos || n == L"common" || n == L"steamapps" ||
                           n.find(L"program files") != std::wstring::npos;
                };
                return likely(a) && !likely(b);
            });
            for (auto r = kids.rbegin(); r != kids.rend(); ++r)
                stack.push_back({ *r, it.depth + 1 });
        }
        if (!hit.empty() || gScan.cancel) break;
    }

    {
        std::lock_guard<std::mutex> lk(gScan.m);
        gScan.found = hit.empty() ? fs::path() : Canon(hit);
    }
    gScan.running = false;
    if (!gScan.cancel) PostMessageW(notify, WM_APP_SCANDONE, 0, 0);
}

static void StopDriveScan()
{
    gScan.cancel = true;
    if (gScan.th.joinable()) gScan.th.join();
    gScan.running = false;
}

static void StartDriveScan(HWND notify)
{
    StopDriveScan();
    gScan.cancel = false;
    gScan.running = true;
    gScan.found.clear();
    gScan.th = std::thread(DriveScanThread, notify);
}

//=====================================================================
// Extra install-time checks
//=====================================================================

// Remove stray copies of our script anywhere else under Mods (e.g. a zip
// extracted into the wrong place) - duplicates break script compilation.
static int RemoveStrayCopies(const fs::path& game)
{
    int removed = 0;
    fs::path mods = game / L"Mods";
    fs::path ours = Lower(Canon(mods / kModFolder / kScriptRel).wstring());
    if (!DirExists(mods)) return 0;

    std::error_code ec;
    std::vector<fs::path> victims;
    for (fs::recursive_directory_iterator it(mods, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code ec2;
        if (!it->is_regular_file(ec2)) continue;
        fs::path p = it->path();
        if (Lower(p.extension().wstring()) != L".ws") continue;
        if (Lower(Canon(p).wstring()) == ours.wstring()) continue;

        bool ourFile = _wcsicmp(p.filename().c_str(), L"JustinCheats.ws") == 0;
        if (!ourFile && it->file_size(ec2) < 4 * 1024 * 1024)
        {
            std::string body;
            if (ReadAllBytes(p, body) && body.find("function JC_RunActions") != std::string::npos) ourFile = true;
        }
        if (ourFile) victims.push_back(p);
    }

    for (auto& v : victims)
    {
        if (RemoveFileSafe(v)) ++removed;
    }
    return removed;
}

static fs::path DocumentsDir()
{
    PWSTR p = nullptr;
    fs::path out;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &p)))
    {
        out = p;
        CoTaskMemFree(p);
    }
    return out;
}

//=====================================================================
// filelist editing (keeps the original encoding)
//=====================================================================

enum class Enc { Ansi, Utf8Bom, Utf16LE };

static bool ReadText(const fs::path& p, std::wstring& out, Enc& enc)
{
    std::string b;
    if (!ReadAllBytes(p, b)) return false;

    if (b.size() >= 2 && (unsigned char)b[0] == 0xFF && (unsigned char)b[1] == 0xFE)
    {
        enc = Enc::Utf16LE;
        out.assign(reinterpret_cast<const wchar_t*>(b.data() + 2), (b.size() - 2) / 2);
    }
    else if (b.size() >= 3 && (unsigned char)b[0] == 0xEF && (unsigned char)b[1] == 0xBB && (unsigned char)b[2] == 0xBF)
    {
        enc = Enc::Utf8Bom;
        out = Utf8ToWide(b.substr(3));
    }
    else
    {
        enc = Enc::Ansi;
        int n = MultiByteToWideChar(CP_ACP, 0, b.data(), (int)b.size(), nullptr, 0);
        out.assign(n, L'\0');
        if (n) MultiByteToWideChar(CP_ACP, 0, b.data(), (int)b.size(), &out[0], n);
    }
    return true;
}

static bool WriteText(const fs::path& p, const std::wstring& t, Enc enc)
{
    std::string b;
    if (enc == Enc::Utf16LE)
    {
        b.assign("\xFF\xFE", 2);
        b.append(reinterpret_cast<const char*>(t.data()), t.size() * sizeof(wchar_t));
    }
    else if (enc == Enc::Utf8Bom)
    {
        b.assign("\xEF\xBB\xBF", 3);
        b += WideToUtf8(t);
    }
    else
    {
        int n = WideCharToMultiByte(CP_ACP, 0, t.data(), (int)t.size(), nullptr, 0, nullptr, nullptr);
        b.assign(n, '\0');
        if (n) WideCharToMultiByte(CP_ACP, 0, t.data(), (int)t.size(), &b[0], n, nullptr, nullptr);
    }
    return WriteAllBytes(p, b);
}

static bool TextHasListLine(const std::wstring& t)
{
    for (auto& l : SplitLines(t))
        if (_wcsicmp(Trim(l).c_str(), kListLine) == 0) return true;
    return false;
}

enum class ListResult { Added, AlreadyThere, Missing, Failed };

static ListResult AddListLine(const fs::path& p)
{
    std::error_code ec;
    if (!fs::exists(p, ec)) return ListResult::Missing;

    std::wstring t; Enc enc;
    if (!ReadText(p, t, enc)) return ListResult::Failed;
    if (TextHasListLine(t)) return ListResult::AlreadyThere;

    fs::path bak = p; bak += L".bak";
    if (!fs::exists(bak, ec)) fs::copy_file(p, bak, ec);

    if (!t.empty() && t.back() != L'\n') t += L"\r\n";
    t += kListLine;
    t += L"\r\n";
    return WriteText(p, t, enc) ? ListResult::Added : ListResult::Failed;
}

static bool RemoveListLine(const fs::path& p)
{
    std::error_code ec;
    if (!fs::exists(p, ec)) return true;

    std::wstring t; Enc enc;
    if (!ReadText(p, t, enc)) return false;
    if (!TextHasListLine(t)) return true;

    std::wstring out;
    auto lines = SplitLines(t);
    bool first = true;
    for (auto& l : lines)
    {
        if (_wcsicmp(Trim(l).c_str(), kListLine) == 0) continue;
        if (!first) out += L"\r\n";
        out += l;
        first = false;
    }
    return WriteText(p, out, enc);
}

static bool ListHasLine(const fs::path& p)
{
    std::wstring t; Enc enc;
    return ReadText(p, t, enc) && TextHasListLine(t);
}

static std::string ScriptBytes()
{
    std::string s;
    for (auto part : kScriptParts) s += part;
    return s;
}

static std::string XmlBytes()
{
    std::wstring w;
    for (auto part : kXmlParts) w += part;

    std::wstring crlf;
    crlf.reserve(w.size() + w.size() / 20);
    for (wchar_t ch : w)
    {
        if (ch == L'\r') continue;
        if (ch == L'\n') crlf += L"\r\n";
        else crlf += ch;
    }

    std::string b("\xFF\xFE", 2);
    b.append(reinterpret_cast<const char*>(crlf.data()), crlf.size() * sizeof(wchar_t));
    return b;
}

//=====================================================================
// Settings clean-up (uninstall) - removes an [ini section] from a file
//=====================================================================

static bool RemoveIniSection(const fs::path& f, const std::wstring& sectionName, bool& changed)
{
    changed = false;
    if (!FileExists(f)) return true;

    std::wstring t; Enc enc;
    if (!ReadText(f, t, enc)) return false;

    std::wstring header = L"[" + sectionName + L"]";
    auto lines = SplitLines(t);
    std::vector<std::wstring> kept;
    bool skipping = false;
    for (auto& l : lines)
    {
        std::wstring tl = Trim(l);
        if (!tl.empty() && tl[0] == L'[')
            skipping = _wcsicmp(tl.c_str(), header.c_str()) == 0;
        if (skipping) { changed = true; continue; }
        kept.push_back(l);
    }
    if (!changed) return true;

    std::wstring out;
    for (size_t i = 0; i < kept.size(); ++i) { if (i) out += L"\r\n"; out += kept[i]; }

    // keep the user's read-only choice
    DWORD attr = GetFileAttributesW(f.c_str());
    ClearReadOnly(f);
    bool ok = WriteText(f, out, enc);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY))
        SetFileAttributesW(f.c_str(), attr);
    return ok;
}

// Replaces (or adds) an [ini section] with the given lines.
static bool SetIniSection(const fs::path& f, const std::wstring& sectionName, const std::wstring& body)
{
    if (!FileExists(f)) return true;   // the game creates it on first launch; defaults then come from the script

    bool removedOld = false;
    if (!RemoveIniSection(f, sectionName, removedOld)) return false;

    std::wstring t; Enc enc;
    if (!ReadText(f, t, enc)) return false;
    if (!t.empty() && t.back() != L'\n') t += L"\r\n";
    t += L"[" + sectionName + L"]\r\n";
    for (auto& line : SplitLines(body))
        if (!Trim(line).empty()) t += line + L"\r\n";

    DWORD attr = GetFileAttributesW(f.c_str());
    ClearReadOnly(f);
    bool ok = WriteText(f, t, enc);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY))
        SetFileAttributesW(f.c_str(), attr);
    return ok;
}

//=====================================================================
// Conflict scanner - other mods that REPLACE the same game functions
// jliggs hooks (two replacements of one function break compilation,
// and a replacement can silently drop our hook).
//=====================================================================

struct Hook { std::wstring cls, fn; };

static std::vector<Hook> ParseHooks(const std::string& text, bool replaceOnly)
{
    std::vector<Hook> out;
    static const std::regex reAny(R"(@(wrapMethod|replaceMethod)\s*\(\s*(\w+)\s*\)\s*(?:\w+\s+)*?function\s+(\w+))");
    for (std::sregex_iterator it(text.begin(), text.end(), reAny), end; it != end; ++it)
    {
        if (replaceOnly && (*it)[1].str() != "replaceMethod") continue;
        out.push_back({ Utf8ToWide((*it)[2].str()), Utf8ToWide((*it)[3].str()) });
    }
    return out;
}

static std::vector<std::wstring> FindConflicts(const fs::path& game, std::vector<std::wstring>& details)
{
    std::vector<std::wstring> mods;
    details.clear();

    fs::path modsDir = game / L"Mods";
    if (!DirExists(modsDir)) return mods;

    std::vector<Hook> ours = ParseHooks(ScriptBytes(), false);
    std::wstring ourDir = Lower(Canon(modsDir / kModFolder).wstring());

    std::error_code ec;
    for (fs::recursive_directory_iterator it(modsDir, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code ec2;
        if (!it->is_regular_file(ec2)) continue;
        if (Lower(it->path().extension().wstring()) != L".ws") continue;
        if (it->file_size(ec2) > 8 * 1024 * 1024) continue;

        std::wstring full = Lower(Canon(it->path()).wstring());
        if (full.rfind(ourDir, 0) == 0) continue;

        std::string body;
        if (!ReadAllBytes(it->path(), body)) continue;
        if (body.find("@replaceMethod") == std::string::npos) continue;

        // which mod folder is this in?
        fs::path rel = fs::relative(it->path(), modsDir, ec2);
        std::wstring modName = rel.empty() ? it->path().filename().wstring() : rel.begin()->wstring();

        for (auto& theirs : ParseHooks(body, true))
        {
            for (auto& mine : ours)
            {
                if (_wcsicmp(theirs.cls.c_str(), mine.cls.c_str()) == 0 && _wcsicmp(theirs.fn.c_str(), mine.fn.c_str()) == 0)
                {
                    details.push_back(modName + L" replaces " + theirs.cls + L"." + theirs.fn);
                    bool listed = false;
                    for (auto& m : mods) if (_wcsicmp(m.c_str(), modName.c_str()) == 0) listed = true;
                    if (!listed) mods.push_back(modName);
                }
            }
        }
    }
    return mods;
}

//=====================================================================
// Launch through the right store
//=====================================================================

static std::wstring EpicAppNameFor(const fs::path& game)
{
    std::error_code ec;
    wchar_t progData[MAX_PATH] = L"C:\\ProgramData";
    GetEnvironmentVariableW(L"ProgramData", progData, MAX_PATH);
    fs::path manifests = fs::path(progData) / L"Epic\\EpicGamesLauncher\\Data\\Manifests";
    if (!DirExists(manifests)) return L"";

    std::wstring want = Lower(Canon(game).wstring());
    for (fs::directory_iterator d(manifests, ec), end; !ec && d != end; d.increment(ec))
    {
        if (d->path().extension() != L".item") continue;
        std::string j;
        if (!ReadAllBytes(d->path(), j)) continue;
        std::string loc = AcfValue(j, "InstallLocation");
        if (loc.empty()) continue;
        if (Lower(Canon(fs::path(Utf8ToWide(loc))).wstring()) != want) continue;
        std::string app = AcfValue(j, "AppName");
        if (!app.empty()) return Utf8ToWide(app);
    }
    return L"";
}

static bool LaunchGame(const fs::path& game)
{
    std::wstring g = game.wstring();

    if (ContainsI(g, L"\\steamapps\\"))
    {
        Log(L"Launch: Steam (steam://rungameid/292030)");
        if (OpenUnelevated(L"steam://rungameid/292030")) return true;
    }

    std::wstring epic = EpicAppNameFor(game);
    if (!epic.empty())
    {
        Log(L"Launch: Epic (" + epic + L")");
        if (OpenUnelevated(L"com.epicgames.launcher://apps/" + epic + L"?action=launch&silent=true")) return true;
    }

    fs::path exe = GameExe(game);
    if (exe.empty()) { Log(L"Launch: witcher3.exe not found"); return false; }
    Log(L"Launch: " + exe.wstring());
    return OpenUnelevated(exe.wstring());
}

static fs::path BrowseForFolder(HWND owner)
{
    fs::path result;
    IFileOpenDialog* dlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))))
        return result;

    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->SetTitle(L"Select your Witcher 3 folder");

    if (SUCCEEDED(dlg->Show(owner)))
    {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item)))
        {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)))
            {
                result = path;
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dlg->Release();
    return result;
}

//=====================================================================
// UI layout (logical 96-dpi units, scaled at draw time)
//=====================================================================

static const float W = 620.f, H = 470.f;
static const float BL = 20.f, BT = 72.f, BR = 600.f, BB = 450.f, CH = 24.f;   // body
static const float MCX = 310.f, MCY = 80.f, MR = 60.f;                          // medallion

struct Btn
{
    RectF r;
    float anim = 0.f;
    bool hover = false;
    bool down = false;
    bool enabled = true;
    bool visible = true;
};

struct Ember { float x, y, vx, vy, life, maxLife, size, phase; };

struct Step
{
    std::wstring label;
    std::function<bool(std::wstring&)> fn;
};

enum class Mode { NoGame, Scanning, Ready, Installed, Working, Done, Error };

static const Color kGold(255, 214, 180, 110);
static const Color kRed(255, 228, 82, 62);
static const Color kGreen(255, 150, 210, 120);
static const Color kGrey(255, 140, 134, 126);

struct App
{
    HWND hwnd = nullptr;
    float scale = 1.f;
    int pw = 0, ph = 0;

    HDC memDC = nullptr;
    HBITMAP dib = nullptr, oldBmp = nullptr;
    void* bits = nullptr;
    Bitmap* staticLayer = nullptr;
    Region* bodyRegion = nullptr;

    FontFamily* serif = nullptr;
    FontFamily* sans = nullptr;
    Font* fTitle = nullptr;
    Font* fSub = nullptr;
    Font* fSub2 = nullptr;
    Font* fLabel = nullptr;
    Font* fPath = nullptr;
    Font* fStatus = nullptr;
    Font* fSmall = nullptr;
    Font* fBtn = nullptr;
    Font* fBtnSmall = nullptr;

    Btn install, change, close, minimize, uninstall, scanLink, report;
    std::vector<std::wstring> conflicts;
    std::vector<fs::path> found;
    std::wstring lastInstallNote;
    Btn* pressed = nullptr;
    bool tracking = false;

    Mode mode = Mode::NoGame;
    Mode modeBeforeWork = Mode::Ready;
    bool installed = false;
    bool nextGen = true;
    fs::path game;

    std::wstring status, sub;
    Color statusColor = kGold, subColor = kGrey;

    float progress = 0.f, progressTarget = 0.f;
    bool showProgress = false;

    std::vector<Step> steps;
    size_t stepIdx = 0;
    DWORD nextStepTick = 0;
    bool workIsUninstall = false;
    bool freshInstall = false;

    DWORD uninstallArmedAt = 0;

    std::vector<Ember> embers;
    std::mt19937 rng{ 0x6A6C6967 };
    DWORD startTick = 0;
    float fade = 0.f;
};

static App A;

static float Rand(float a, float b) { return std::uniform_real_distribution<float>(a, b)(A.rng); }

static Color Lerp(const Color& a, const Color& b, float t)
{
    t = std::clamp(t, 0.f, 1.f);
    auto l = [t](BYTE x, BYTE y) { return (BYTE)(x + (y - x) * t); };
    return Color(l(a.GetA(), b.GetA()), l(a.GetR(), b.GetR()), l(a.GetG(), b.GetG()), l(a.GetB(), b.GetB()));
}

static void ChamferPoly(GraphicsPath& p, float l, float t, float r, float b, float c)
{
    PointF pts[8] = {
        { l + c, t }, { r - c, t }, { r, t + c }, { r, b - c },
        { r - c, b }, { l + c, b }, { l, b - c }, { l, t + c }
    };
    p.AddPolygon(pts, 8);
}

static float CharWidth(Graphics& g, wchar_t ch, Font* f)
{
    if (ch == L' ') return f->GetSize() * 0.3f;
    RectF out;
    g.MeasureString(&ch, 1, f, PointF(0, 0), StringFormat::GenericTypographic(), &out);
    return out.Width;
}

// Letter-spaced text centred on cx.
static void DrawTracked(Graphics& g, const std::wstring& s, Font* f, float cx, float y, float track, const Brush* br, bool shadow = true)
{
    if (s.empty()) return;
    std::vector<float> w;
    float total = 0.f;
    for (wchar_t ch : s) { float cw = CharWidth(g, ch, f); w.push_back(cw); total += cw; }
    total += track * (float)(s.size() - 1);

    SolidBrush sh(Color(190, 0, 0, 0));
    float x = cx - total / 2.f;
    for (size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] != L' ')
        {
            if (shadow) g.DrawString(&s[i], 1, f, PointF(x + 1.2f, y + 1.6f), StringFormat::GenericTypographic(), &sh);
            g.DrawString(&s[i], 1, f, PointF(x, y), StringFormat::GenericTypographic(), br);
        }
        x += w[i] + track;
    }
}

static void DrawCentered(Graphics& g, const std::wstring& s, Font* f, const RectF& r, const Color& c, bool shadow = true)
{
    StringFormat sf;
    sf.SetAlignment(StringAlignmentCenter);
    sf.SetLineAlignment(StringAlignmentCenter);
    sf.SetFormatFlags(StringFormatFlagsNoWrap);
    sf.SetTrimming(StringTrimmingEllipsisCharacter);
    if (shadow)
    {
        SolidBrush sh(Color(170, 0, 0, 0));
        RectF rs(r.X + 1.f, r.Y + 1.2f, r.Width, r.Height);
        g.DrawString(s.c_str(), (INT)s.size(), f, rs, &sf, &sh);
    }
    SolidBrush b(c);
    g.DrawString(s.c_str(), (INT)s.size(), f, r, &sf, &b);
}

static void Diamond(Graphics& g, float cx, float cy, float r, const Color& fill, const Color& edge)
{
    PointF pts[4] = { { cx, cy - r }, { cx + r, cy }, { cx, cy + r }, { cx - r, cy } };
    SolidBrush b(fill);
    g.FillPolygon(&b, pts, 4);
    Pen p(edge, 0.8f);
    g.DrawPolygon(&p, pts, 4);
}

//=====================================================================
// Fonts
//=====================================================================

static void CreateFonts()
{
    const wchar_t* serifs[] = { L"Palatino Linotype", L"Book Antiqua", L"Georgia", L"Times New Roman" };
    for (auto name : serifs)
    {
        auto* ff = new FontFamily(name);
        if (ff->IsAvailable()) { A.serif = ff; break; }
        delete ff;
    }
    if (!A.serif) A.serif = FontFamily::GenericSerif()->Clone();

    A.sans = new FontFamily(L"Segoe UI");
    if (!A.sans->IsAvailable()) { delete A.sans; A.sans = FontFamily::GenericSansSerif()->Clone(); }

    A.fTitle    = new Font(A.serif, 42.f, FontStyleBold, UnitPixel);
    A.fSub      = new Font(A.serif, 12.5f, FontStyleBold, UnitPixel);
    A.fSub2     = new Font(A.serif, 13.f, FontStyleItalic, UnitPixel);
    A.fLabel    = new Font(A.serif, 10.f, FontStyleBold, UnitPixel);
    A.fPath     = new Font(A.sans, 12.f, FontStyleRegular, UnitPixel);
    A.fStatus   = new Font(A.serif, 14.f, FontStyleRegular, UnitPixel);
    A.fSmall    = new Font(A.sans, 11.f, FontStyleRegular, UnitPixel);
    A.fBtn      = new Font(A.serif, 18.f, FontStyleBold, UnitPixel);
    A.fBtnSmall = new Font(A.serif, 10.5f, FontStyleBold, UnitPixel);
}

static void DeleteFonts()
{
    delete A.fTitle; delete A.fSub; delete A.fSub2; delete A.fLabel; delete A.fPath;
    delete A.fStatus; delete A.fSmall; delete A.fBtn; delete A.fBtnSmall;
    delete A.serif; delete A.sans;
}

//=====================================================================
// Static layer (drawn once): shadow, body, texture, border, medallion
// ring, titles, folder box frame
//=====================================================================

static void BuildStaticLayer()
{
    A.staticLayer = new Bitmap(A.pw, A.ph, PixelFormat32bppPARGB);
    Graphics g(A.staticLayer);
    g.Clear(Color(0, 0, 0, 0));
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.ScaleTransform(A.scale, A.scale);

    GraphicsPath poly;
    ChamferPoly(poly, BL, BT, BR, BB, CH);
    GraphicsPath circ;
    circ.AddEllipse(MCX - MR - 4.f, MCY - MR - 4.f, (MR + 4.f) * 2.f, (MR + 4.f) * 2.f);

    Region body(&poly);
    body.Union(&circ);

    // --- soft drop shadow ---
    for (int i = 9; i >= 1; --i)
    {
        Pen sp(Color(12, 0, 0, 0), (REAL)(i * 2.2f));
        sp.SetLineJoin(LineJoinRound);
        GraphicsState st = g.Save();
        g.TranslateTransform(0.f, 4.f);
        g.DrawPath(&sp, &poly);
        g.DrawPath(&sp, &circ);
        g.Restore(st);
    }

    // --- body fill ---
    LinearGradientBrush fill(RectF(BL, BT, BR - BL, BB - BT), Color(255, 31, 29, 28), Color(255, 11, 10, 10), LinearGradientModeVertical);
    g.FillRegion(&fill, &body);

    g.SetClip(&body);

    // stone/leather grain
    SolidBrush grain(Color(0, 0, 0, 0));
    for (int i = 0; i < 9000; ++i)
    {
        float x = Rand(BL, BR), y = Rand(MCY - MR - 4.f, BB);
        bool light = Rand(0.f, 1.f) < 0.5f;
        BYTE a = (BYTE)Rand(5.f, 20.f);
        grain.SetColor(light ? Color(a, 255, 240, 220) : Color((BYTE)(a + 10), 0, 0, 0));
        g.FillRectangle(&grain, x, y, 1.f, 1.f);
    }

    // faint brush strokes
    for (int i = 0; i < 26; ++i)
    {
        float y = Rand(BT + 10.f, BB - 10.f);
        float x = Rand(BL - 40.f, BR - 120.f);
        Pen stroke(Color((BYTE)Rand(4.f, 10.f), 255, 230, 200), Rand(1.f, 3.f));
        g.DrawLine(&stroke, x, y, x + Rand(80.f, 260.f), y + Rand(-6.f, 6.f));
    }

    // crimson glow under the medallion
    {
        GraphicsPath ge;
        ge.AddEllipse(MCX - 280.f, BT - 130.f, 560.f, 290.f);
        PathGradientBrush pg(&ge);
        pg.SetCenterColor(Color(55, 150, 18, 18));
        Color sc[1] = { Color(0, 150, 18, 18) };
        INT n = 1;
        pg.SetSurroundColors(sc, &n);
        g.FillPath(&pg, &ge);
    }

    // vignette
    {
        GraphicsPath gv;
        gv.AddEllipse(BL - 160.f, BT - 140.f, (BR - BL) + 320.f, (BB - BT) + 290.f);
        PathGradientBrush pv(&gv);
        pv.SetCenterColor(Color(0, 0, 0, 0));
        Color vs[1] = { Color(200, 0, 0, 0) };
        INT n = 1;
        pv.SetSurroundColors(vs, &n);
        pv.SetFocusScales(0.55f, 0.5f);
        g.FillPath(&pv, &gv);
    }

    g.ResetClip();

    // --- borders ---
    {
        Pen outer(Color(255, 0, 0, 0), 4.f);
        outer.SetLineJoin(LineJoinMiter);
        g.DrawPath(&outer, &poly);

        LinearGradientBrush steel(PointF(0.f, BT), PointF(0.f, BB), Color(255, 215, 215, 218), Color(255, 82, 82, 86));
        Pen bp(&steel, 2.2f);
        bp.SetLineJoin(LineJoinMiter);
        g.DrawPath(&bp, &poly);

        GraphicsPath inner;
        ChamferPoly(inner, BL + 7.f, BT + 7.f, BR - 7.f, BB - 7.f, CH - 4.f);
        Pen ip(Color(170, 140, 24, 22), 1.f);
        g.DrawPath(&ip, &inner);

        GraphicsPath inner2;
        ChamferPoly(inner2, BL + 10.f, BT + 10.f, BR - 10.f, BB - 10.f, CH - 6.f);
        Pen ip2(Color(40, 220, 200, 170), 0.7f);
        g.DrawPath(&ip2, &inner2);
    }

    // corner + side ornaments
    {
        Color f(255, 200, 200, 204), e(255, 40, 40, 40);
        float o = CH / 2.f + 2.f;
        Diamond(g, BL + o, BT + o, 4.f, f, e);
        Diamond(g, BR - o, BT + o, 4.f, f, e);
        Diamond(g, BL + o, BB - o, 4.f, f, e);
        Diamond(g, BR - o, BB - o, 4.f, f, e);
        float my = (BT + BB) / 2.f;
        Diamond(g, BL, my, 5.f, Color(255, 150, 26, 22), Color(255, 210, 210, 210));
        Diamond(g, BR, my, 5.f, Color(255, 150, 26, 22), Color(255, 210, 210, 210));
        Diamond(g, MCX, BB, 5.f, Color(255, 150, 26, 22), Color(255, 210, 210, 210));
    }

    // --- medallion ring ---
    {
        SolidBrush shadow(Color(140, 0, 0, 0));
        g.FillEllipse(&shadow, MCX - MR - 3.f, MCY - MR + 1.f, (MR + 3.f) * 2.f, (MR + 3.f) * 2.f);

        LinearGradientBrush ring(RectF(MCX - MR, MCY - MR, MR * 2.f, MR * 2.f), Color(255, 240, 240, 244), Color(255, 66, 66, 70), 50.f);
        g.FillEllipse(&ring, MCX - MR, MCY - MR, MR * 2.f, MR * 2.f);

        Pen edge(Color(255, 20, 20, 20), 1.6f);
        g.DrawEllipse(&edge, MCX - MR, MCY - MR, MR * 2.f, MR * 2.f);

        // engraved ticks
        for (int i = 0; i < 60; ++i)
        {
            float a = (float)i * 6.f * 3.14159265f / 180.f;
            bool major = (i % 5) == 0;
            float r1 = MR - 11.f, r2 = major ? MR - 2.5f : MR - 6.f;
            Pen tp(Color(major ? 230 : 170, 30, 30, 32), major ? 1.8f : 1.f);
            g.DrawLine(&tp, MCX + cosf(a) * r1, MCY + sinf(a) * r1, MCX + cosf(a) * r2, MCY + sinf(a) * r2);
        }

        // inner disk
        float ir = MR - 13.f;
        GraphicsPath dp;
        dp.AddEllipse(MCX - ir, MCY - ir, ir * 2.f, ir * 2.f);
        PathGradientBrush disk(&dp);
        disk.SetCenterColor(Color(255, 36, 33, 32));
        Color ds[1] = { Color(255, 7, 7, 7) };
        INT n = 1;
        disk.SetSurroundColors(ds, &n);
        g.FillPath(&disk, &dp);

        Pen rim(Color(255, 130, 130, 134), 1.3f);
        g.DrawEllipse(&rim, MCX - ir, MCY - ir, ir * 2.f, ir * 2.f);
        Pen redRim(Color(170, 160, 26, 22), 1.f);
        g.DrawEllipse(&redRim, MCX - ir + 4.f, MCY - ir + 4.f, (ir - 4.f) * 2.f, (ir - 4.f) * 2.f);

        // compass studs
        float sr = MR - 6.5f;
        Diamond(g, MCX, MCY - sr, 3.5f, Color(255, 150, 24, 20), Color(255, 230, 230, 230));
        Diamond(g, MCX + sr, MCY, 3.5f, Color(255, 150, 24, 20), Color(255, 230, 230, 230));
        Diamond(g, MCX, MCY + sr, 3.5f, Color(255, 150, 24, 20), Color(255, 230, 230, 230));
        Diamond(g, MCX - sr, MCY, 3.5f, Color(255, 150, 24, 20), Color(255, 230, 230, 230));
    }

    // --- titles ---
    {
        LinearGradientBrush silver(PointF(0.f, 152.f), PointF(0.f, 196.f), Color(255, 250, 250, 252), Color(255, 140, 140, 146));
        DrawTracked(g, L"JLIGGS", A.fTitle, MCX, 150.f, 9.f, &silver);

        SolidBrush red(Color(255, 196, 44, 36));
        DrawTracked(g, L"CHEAT MENU INSTALLER", A.fSub, MCX, 202.f, 3.5f, &red);

        DrawCentered(g, L"for The Witcher 3: Wild Hunt", A.fSub2, RectF(BL, 218.f, BR - BL, 20.f), Color(255, 160, 150, 136));

        // divider
        LinearGradientBrush l1(PointF(130.f, 0.f), PointF(298.f, 0.f), Color(0, 200, 200, 200), Color(220, 200, 200, 200));
        Pen pl1(&l1, 1.f);
        g.DrawLine(&pl1, 130.f, 247.f, 298.f, 247.f);
        LinearGradientBrush l2(PointF(322.f, 0.f), PointF(490.f, 0.f), Color(220, 200, 200, 200), Color(0, 200, 200, 200));
        Pen pl2(&l2, 1.f);
        g.DrawLine(&pl2, 322.f, 247.f, 490.f, 247.f);
        Diamond(g, MCX, 247.f, 4.5f, Color(255, 150, 24, 20), Color(255, 220, 220, 220));
        Diamond(g, 298.f, 247.f, 1.8f, Color(255, 200, 200, 200), Color(255, 200, 200, 200));
        Diamond(g, 322.f, 247.f, 1.8f, Color(255, 200, 200, 200), Color(255, 200, 200, 200));

        // folder label
        SolidBrush gold(Color(255, 176, 146, 90));
        DrawTracked(g, L"GAME FOLDER", A.fLabel, 102.f, 258.f, 2.f, &gold, false);
    }

    // --- folder box frame ---
    {
        SolidBrush box(Color(235, 9, 9, 9));
        g.FillRectangle(&box, 60.f, 274.f, 500.f, 32.f);
        Pen inShadow(Color(160, 0, 0, 0), 2.f);
        g.DrawLine(&inShadow, 61.f, 275.5f, 559.f, 275.5f);
        Pen frame(Color(255, 74, 70, 64), 1.f);
        g.DrawRectangle(&frame, 60.f, 274.f, 500.f, 32.f);
    }

    // body region for clipping embers later
    A.bodyRegion = body.Clone();
}

//=====================================================================
// Dynamic drawing
//=====================================================================

static void DrawSword(Graphics& g, float angle)
{
    GraphicsState st = g.Save();
    g.TranslateTransform(MCX, MCY);
    g.RotateTransform(angle);

    PointF blade[5] = { { -3.2f, 12.f }, { -3.2f, -23.f }, { 0.f, -33.f }, { 3.2f, -23.f }, { 3.2f, 12.f } };
    LinearGradientBrush bb(PointF(-4.f, 0.f), PointF(4.f, 0.f), Color(255, 140, 140, 146), Color(255, 248, 248, 252));
    g.FillPolygon(&bb, blade, 5);
    Pen edge(Color(255, 25, 25, 25), 0.9f);
    g.DrawPolygon(&edge, blade, 5);
    Pen fuller(Color(140, 90, 90, 96), 0.8f);
    g.DrawLine(&fuller, 0.f, 10.f, 0.f, -26.f);

    LinearGradientBrush guard(PointF(0.f, 12.f), PointF(0.f, 16.f), Color(255, 220, 190, 120), Color(255, 120, 92, 46));
    g.FillRectangle(&guard, -11.f, 12.f, 22.f, 3.8f);
    g.DrawRectangle(&edge, -11.f, 12.f, 22.f, 3.8f);

    SolidBrush grip(Color(255, 64, 40, 28));
    g.FillRectangle(&grip, -1.9f, 15.8f, 3.8f, 10.5f);
    Pen wrap(Color(180, 25, 15, 10), 0.7f);
    for (float y = 17.f; y < 26.f; y += 2.2f) g.DrawLine(&wrap, -1.9f, y, 1.9f, y + 1.f);

    g.FillEllipse(&guard, -3.2f, 26.f, 6.4f, 6.4f);
    g.DrawEllipse(&edge, -3.2f, 26.f, 6.4f, 6.4f);

    g.Restore(st);
}

static void DrawMedallionLive(Graphics& g, float t)
{
    float ir = MR - 15.f;
    float pulse = 0.5f + 0.5f * sinf(t * 2.1f);

    GraphicsPath gp;
    gp.AddEllipse(MCX - ir, MCY - ir, ir * 2.f, ir * 2.f);
    PathGradientBrush glow(&gp);
    glow.SetCenterColor(Color((BYTE)(90 + 90 * pulse), 210, 32, 24));
    Color sc[1] = { Color(0, 120, 10, 10) };
    INT n = 1;
    glow.SetSurroundColors(sc, &n);
    g.FillPath(&glow, &gp);

    DrawSword(g, -38.f);
    DrawSword(g, 38.f);

    // centre gem
    GraphicsPath gem;
    gem.AddEllipse(MCX - 4.5f, MCY - 4.5f, 9.f, 9.f);
    PathGradientBrush gb(&gem);
    gb.SetCenterPoint(PointF(MCX - 1.2f, MCY - 1.5f));
    gb.SetCenterColor(Color(255, 255, (BYTE)(120 + 60 * pulse), 90));
    Color gs[1] = { Color(255, 110, 8, 8) };
    gb.SetSurroundColors(gs, &n);
    g.FillPath(&gb, &gem);
    Pen ge(Color(255, 30, 10, 10), 0.8f);
    g.DrawEllipse(&ge, MCX - 4.5f, MCY - 4.5f, 9.f, 9.f);
}

static void DrawEmbers(Graphics& g)
{
    g.SetClip(A.bodyRegion);
    SolidBrush b(Color(0, 0, 0, 0));
    for (auto& e : A.embers)
    {
        float k = sinf(3.14159265f * (e.life / e.maxLife));
        BYTE a = (BYTE)std::clamp(k * 210.f, 0.f, 255.f);
        b.SetColor(Color((BYTE)(a / 5), 255, 110, 30));
        g.FillEllipse(&b, e.x - e.size * 2.f, e.y - e.size * 2.f, e.size * 4.f, e.size * 4.f);
        b.SetColor(Color(a, 255, (BYTE)(150 + 60 * k), 70));
        g.FillEllipse(&b, e.x - e.size / 2.f, e.y - e.size / 2.f, e.size, e.size);
    }
    g.ResetClip();
}

static std::wstring InstallLabel()
{
    switch (A.mode)
    {
    case Mode::NoGame:    return L"BROWSE FOR GAME";
    case Mode::Scanning:  return L"BROWSE MANUALLY";
    case Mode::Ready:     return L"INSTALL";
    case Mode::Installed: return L"REINSTALL";
    case Mode::Working:   return A.workIsUninstall ? L"REMOVING..." : L"INSTALLING...";
    case Mode::Done:      return L"LAUNCH GAME";
    case Mode::Error:     return L"TRY AGAIN";
    }
    return L"INSTALL";
}

static void DrawInstallButton(Graphics& g)
{
    Btn& b = A.install;
    RectF r = b.r;
    float press = b.down && b.hover ? 1.f : 0.f;
    r.Y += press;

    GraphicsPath p;
    ChamferPoly(p, r.X, r.Y, r.X + r.Width, r.Y + r.Height, 11.f);

    bool enabled = b.enabled;

    // hover glow
    if (enabled && b.anim > 0.01f)
    {
        for (int i = 6; i >= 1; --i)
        {
            Pen gp(Color((BYTE)(16 * b.anim), 230, 50, 36), (REAL)(i * 2.6f));
            gp.SetLineJoin(LineJoinRound);
            g.DrawPath(&gp, &p);
        }
    }

    Color top, bot;
    if (!enabled)
    {
        top = Color(255, 60, 56, 54);
        bot = Color(255, 34, 32, 31);
    }
    else
    {
        top = Lerp(Color(255, 150, 24, 20), Color(255, 196, 40, 30), b.anim);
        bot = Lerp(Color(255, 78, 10, 8), Color(255, 112, 16, 12), b.anim);
    }
    LinearGradientBrush fill(r, top, bot, LinearGradientModeVertical);
    g.FillPath(&fill, &p);

    // shine
    {
        GraphicsPath sp;
        ChamferPoly(sp, r.X + 3.f, r.Y + 3.f, r.X + r.Width - 3.f, r.Y + r.Height / 2.f, 8.f);
        LinearGradientBrush shine(RectF(r.X, r.Y, r.Width, r.Height / 2.f), Color(55, 255, 255, 255), Color(0, 255, 255, 255), LinearGradientModeVertical);
        g.FillPath(&shine, &sp);
    }

    LinearGradientBrush steel(PointF(0.f, r.Y), PointF(0.f, r.Y + r.Height), Color(255, 235, 235, 238), Color(255, 96, 96, 100));
    Pen border(&steel, 1.8f);
    border.SetLineJoin(LineJoinMiter);
    g.DrawPath(&border, &p);

    GraphicsPath ip;
    ChamferPoly(ip, r.X + 4.f, r.Y + 4.f, r.X + r.Width - 4.f, r.Y + r.Height - 4.f, 8.f);
    Pen inner(Color(enabled ? 120 : 60, 235, 196, 120), 0.8f);
    g.DrawPath(&inner, &ip);

    Diamond(g, r.X + 13.f, r.Y + r.Height / 2.f, 3.f, Color(255, 225, 225, 228), Color(255, 30, 30, 30));
    Diamond(g, r.X + r.Width - 13.f, r.Y + r.Height / 2.f, 3.f, Color(255, 225, 225, 228), Color(255, 30, 30, 30));

    SolidBrush tb(enabled ? Color(255, 246, 236, 220) : Color(255, 150, 144, 136));
    DrawTracked(g, InstallLabel(), A.fBtn, r.X + r.Width / 2.f, r.Y + r.Height / 2.f - 11.f, 2.6f, &tb);
}

static void DrawSmallButton(Graphics& g, Btn& b, const std::wstring& text)
{
    if (!b.visible) return;
    RectF r = b.r;
    GraphicsPath p;
    ChamferPoly(p, r.X, r.Y, r.X + r.Width, r.Y + r.Height, 5.f);

    SolidBrush fill(b.enabled ? Lerp(Color(255, 30, 28, 27), Color(255, 96, 18, 14), b.anim) : Color(255, 24, 23, 22));
    g.FillPath(&fill, &p);
    Pen edge(b.enabled ? Lerp(Color(255, 120, 118, 116), Color(255, 225, 225, 228), b.anim) : Color(255, 60, 58, 56), 1.f);
    g.DrawPath(&edge, &p);

    SolidBrush tb(b.enabled ? Lerp(Color(255, 200, 194, 184), Color(255, 255, 255, 255), b.anim) : Color(255, 90, 86, 82));
    DrawTracked(g, text, A.fBtnSmall, r.X + r.Width / 2.f, r.Y + r.Height / 2.f - 6.5f, 1.4f, &tb, false);
}

static void DrawWindowButtons(Graphics& g)
{
    // minimise
    {
        Btn& b = A.minimize;
        if (b.anim > 0.01f)
        {
            SolidBrush hb(Color((BYTE)(90 * b.anim), 120, 120, 125));
            g.FillEllipse(&hb, b.r);
        }
        Pen p(Lerp(Color(255, 150, 146, 140), Color(255, 255, 255, 255), b.anim), 1.6f);
        float cx = b.r.X + b.r.Width / 2.f, cy = b.r.Y + b.r.Height / 2.f;
        g.DrawLine(&p, cx - 5.f, cy + 1.f, cx + 5.f, cy + 1.f);
    }
    // close
    {
        Btn& b = A.close;
        if (b.anim > 0.01f)
        {
            SolidBrush hb(Color((BYTE)(220 * b.anim), 170, 26, 20));
            g.FillEllipse(&hb, b.r);
        }
        Pen p(Lerp(Color(255, 150, 146, 140), Color(255, 255, 255, 255), b.anim), 1.6f);
        float cx = b.r.X + b.r.Width / 2.f, cy = b.r.Y + b.r.Height / 2.f;
        g.DrawLine(&p, cx - 4.5f, cy - 4.5f, cx + 4.5f, cy + 4.5f);
        g.DrawLine(&p, cx + 4.5f, cy - 4.5f, cx - 4.5f, cy + 4.5f);
    }
}

static void DrawProgress(Graphics& g)
{
    if (!A.showProgress) return;
    RectF r(90.f, 355.f, 440.f, 6.f);
    SolidBrush track(Color(255, 18, 17, 16));
    g.FillRectangle(&track, r);
    Pen frame(Color(255, 64, 60, 56), 1.f);
    g.DrawRectangle(&frame, r);

    float w = r.Width * std::clamp(A.progress, 0.f, 1.f);
    if (w > 1.f)
    {
        RectF f(r.X, r.Y, w, r.Height);
        Color end = (A.mode == Mode::Error) ? Color(255, 200, 40, 30) : Color(255, 226, 176, 96);
        LinearGradientBrush fb(RectF(r.X, r.Y, r.Width, r.Height), Color(255, 150, 22, 18), end, LinearGradientModeHorizontal);
        g.FillRectangle(&fb, f);
        SolidBrush shine(Color(70, 255, 255, 255));
        g.FillRectangle(&shine, f.X, f.Y, f.Width, 2.f);

        // spark at the tip
        SolidBrush spark(Color(160, 255, 210, 140));
        g.FillEllipse(&spark, r.X + w - 4.f, r.Y - 1.f, 8.f, 8.f);
    }
}

static void Render()
{
    if (!A.hwnd || !A.bits) return;

    float t = (GetTickCount() - A.startTick) / 1000.f;

    Bitmap frame(A.pw, A.ph, A.pw * 4, PixelFormat32bppPARGB, (BYTE*)A.bits);
    Graphics g(&frame);
    g.SetCompositingMode(CompositingModeSourceCopy);
    g.DrawImage(A.staticLayer, 0, 0, A.pw, A.ph);
    g.SetCompositingMode(CompositingModeSourceOver);

    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.ScaleTransform(A.scale, A.scale);

    DrawEmbers(g);
    DrawMedallionLive(g, t);

    bool guide = (A.mode == Mode::Done);

    // folder path
    if (!guide)
    {
        std::wstring p = A.game.empty() ? (A.mode == Mode::Scanning ? L"Searching..." : L"Not found yet - browse for it or drag the game folder here") : A.game.wstring();
        StringFormat sf;
        sf.SetLineAlignment(StringAlignmentCenter);
        sf.SetFormatFlags(StringFormatFlagsNoWrap);
        sf.SetTrimming(StringTrimmingEllipsisPath);
        SolidBrush pb(A.game.empty() ? kGrey : Color(255, 222, 214, 200));
        g.DrawString(p.c_str(), (INT)p.size(), A.fPath, RectF(70.f, 274.f, 410.f, 32.f), &sf, &pb);
    }
    if (!guide) DrawSmallButton(g, A.change, L"CHANGE");

    if (guide)
    {
        // "How to use" card
        RectF card(44.f, 252.f, 532.f, 112.f);
        SolidBrush cb(Color(248, 13, 12, 12));
        g.FillRectangle(&cb, card);
        Pen cf(Color(255, 74, 70, 64), 1.f);
        g.DrawRectangle(&cf, card);
        Pen top(Color(220, 160, 26, 22), 2.f);
        g.DrawLine(&top, card.X, card.Y + 1.f, card.X + card.Width, card.Y + 1.f);

        SolidBrush gold(Color(255, 214, 180, 110));
        DrawTracked(g, L"INSTALLED  \u2022  HOW TO USE", A.fLabel, MCX, 259.f, 2.f, &gold, false);

        StringFormat sf;
        sf.SetLineAlignment(StringAlignmentCenter);
        sf.SetFormatFlags(StringFormatFlagsNoWrap);
        sf.SetTrimming(StringTrimmingEllipsisCharacter);
        SolidBrush num(Color(255, 210, 50, 40));
        SolidBrush txt(Color(255, 226, 218, 204));
        const wchar_t* lines[3] = {
            L"Start the game and load your save.",
            L"Press Esc  \u2192  jliggs Cheats  (right under Options).",
            L"Toggles work instantly - [Action] items run when you close the menu."
        };
        for (int i = 0; i < 3; ++i)
        {
            float y = 279.f + i * 19.f;
            std::wstring n = std::to_wstring(i + 1) + L".";
            g.DrawString(n.c_str(), (INT)n.size(), A.fStatus, RectF(62.f, y, 24.f, 18.f), &sf, &num);
            g.DrawString(lines[i], -1, A.fStatus, RectF(84.f, y, 480.f, 18.f), &sf, &txt);
        }
        if (!A.sub.empty())
            DrawCentered(g, A.sub, A.fSmall, RectF(50.f, 340.f, 520.f, 18.f), A.subColor, false);
    }
    else
    {
        // status
        DrawCentered(g, A.status, A.fStatus, RectF(40.f, 313.f, 540.f, 20.f), A.statusColor);
        if (!A.sub.empty())
            DrawCentered(g, A.sub, A.fSmall, RectF(40.f, 333.f, 540.f, 16.f), A.subColor, false);
        DrawProgress(g);
    }
    DrawInstallButton(g);

    // uninstall link
    if (A.uninstall.visible)
    {
        bool armed = A.uninstallArmedAt != 0;
        std::wstring txt = armed ? L"Click again to uninstall" : L"Uninstall";
        Color c = armed ? kRed : Lerp(Color(255, 130, 124, 116), Color(255, 235, 90, 70), A.uninstall.anim);
        StringFormat sf;
        sf.SetLineAlignment(StringAlignmentCenter);
        SolidBrush ub(c);
        g.DrawString(txt.c_str(), (INT)txt.size(), A.fSmall, A.uninstall.r, &sf, &ub);
        if (A.uninstall.anim > 0.05f || armed)
        {
            RectF m;
            g.MeasureString(txt.c_str(), (INT)txt.size(), A.fSmall, PointF(0, 0), &m);
            Pen ul(c, 0.8f);
            float y = A.uninstall.r.Y + A.uninstall.r.Height / 2.f + 7.f;
            g.DrawLine(&ul, A.uninstall.r.X + 2.f, y, A.uninstall.r.X + m.Width - 3.f, y);
        }
    }

    // search-all-drives link
    if (A.scanLink.visible)
    {
        std::wstring txt = L"Search all my drives";
        Color c = Lerp(Color(255, 130, 124, 116), Color(255, 235, 90, 70), A.scanLink.anim);
        StringFormat sf;
        sf.SetLineAlignment(StringAlignmentCenter);
        SolidBrush lb(c);
        g.DrawString(txt.c_str(), (INT)txt.size(), A.fSmall, A.scanLink.r, &sf, &lb);
        if (A.scanLink.anim > 0.05f)
        {
            RectF m;
            g.MeasureString(txt.c_str(), (INT)txt.size(), A.fSmall, PointF(0, 0), &m);
            Pen ul(c, 0.8f);
            float y = A.scanLink.r.Y + A.scanLink.r.Height / 2.f + 7.f;
            g.DrawLine(&ul, A.scanLink.r.X + 2.f, y, A.scanLink.r.X + m.Width - 3.f, y);
        }
    }

    // copy report link
    if (A.report.visible)
    {
        std::wstring t = L"Copy install report";
        Color c = Lerp(Color(255, 130, 124, 116), Color(255, 235, 90, 70), A.report.anim);
        StringFormat sf;
        sf.SetAlignment(StringAlignmentCenter);
        sf.SetLineAlignment(StringAlignmentCenter);
        SolidBrush rb(c);
        g.DrawString(t.c_str(), (INT)t.size(), A.fSmall, A.report.r, &sf, &rb);
        if (A.report.anim > 0.05f)
        {
            RectF m;
            g.MeasureString(t.c_str(), (INT)t.size(), A.fSmall, PointF(0, 0), &m);
            Pen ul(c, 0.8f);
            float cx = A.report.r.X + A.report.r.Width / 2.f;
            float y = A.report.r.Y + A.report.r.Height / 2.f + 7.f;
            g.DrawLine(&ul, cx - m.Width / 2.f + 2.f, y, cx + m.Width / 2.f - 3.f, y);
        }
    }

    // version
    {
        StringFormat sf;
        sf.SetAlignment(StringAlignmentFar);
        sf.SetLineAlignment(StringAlignmentCenter);
        SolidBrush vb(Color(255, 105, 100, 94));
        g.DrawString(kVersionText, -1, A.fSmall, RectF(400.f, 424.f, 172.f, 18.f), &sf, &vb);
    }

    DrawWindowButtons(g);

    // push to the layered window
    HDC screen = GetDC(nullptr);
    SIZE sz = { A.pw, A.ph };
    POINT src = { 0, 0 };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE)(255.f * std::clamp(A.fade, 0.f, 1.f)), AC_SRC_ALPHA };
    UpdateLayeredWindow(A.hwnd, screen, nullptr, &sz, A.memDC, &src, 0, &bf, ULW_ALPHA);
    ReleaseDC(nullptr, screen);
}

//=====================================================================
// State
//=====================================================================

static void SetStatus(const std::wstring& s, const Color& c, const std::wstring& sub = L"", const Color& subC = kGrey)
{
    A.status = s; A.statusColor = c;
    A.sub = sub; A.subColor = subC;
}

static void RefreshButtons()
{
    A.install.enabled = A.mode != Mode::Working;
    A.change.enabled = A.mode != Mode::Working;
    A.uninstall.visible = A.installed && A.mode != Mode::Working && A.mode != Mode::Scanning && !A.game.empty();
    A.scanLink.visible = A.mode == Mode::NoGame;
    A.change.visible = A.mode != Mode::Done;
    A.report.visible = A.mode != Mode::Working && A.mode != Mode::Scanning;
    if (!A.uninstall.visible) A.uninstallArmedAt = 0;
}

static void SetGame(const fs::path& g)
{
    StopDriveScan();

    A.game = g;
    A.installed = IsModInstalled(g);
    A.nextGen = IsNextGen(g);
    A.mode = A.installed ? Mode::Installed : Mode::Ready;
    A.showProgress = false;
    A.progress = A.progressTarget = 0.f;

    bool known = false;
    for (auto& f : A.found) if (_wcsicmp(f.c_str(), g.c_str()) == 0) known = true;
    if (!known) A.found.insert(A.found.begin(), g);

    fs::path exe = GameExe(g);
    Log(L"Game folder: " + g.wstring());
    Log(L"  witcher3.exe: " + (exe.empty() ? std::wstring(L"missing") : exe.wstring() + L"  (version " + FileVersionString(exe) + L")"));
    Log(std::wstring(L"  next-gen: ") + (A.nextGen ? L"yes" : L"NO") + L"   jliggs installed: " + (A.installed ? L"yes" : L"no"));
    {
        std::error_code ec;
        std::wstring modsList;
        if (DirExists(g / L"Mods"))
            for (fs::directory_iterator d(g / L"Mods", ec), end; !ec && d != end; d.increment(ec))
                if (d->is_directory()) modsList += (modsList.empty() ? L"" : L", ") + d->path().filename().wstring();
        Log(L"  Mods: " + (modsList.empty() ? std::wstring(L"(none)") : modsList));
    }

    std::vector<std::wstring> details;
    A.conflicts = FindConflicts(g, details);
    for (auto& d : details) Log(L"  CONFLICT: " + d);

    std::wstring sub;
    Color subC = kGrey;
    if (!A.nextGen)
    {
        sub = L"Heads up: this mod needs the next-gen update (v4.04 or newer). Update the game first.";
        subC = kRed;
    }
    else if (!A.conflicts.empty())
    {
        sub = L"Possible conflict with " + A.conflicts[0] +
              (A.conflicts.size() > 1 ? L" and " + std::to_wstring(A.conflicts.size() - 1) + L" more" : L"") +
              L" - if the game shows a script error, disable one of them.";
        subC = kRed;
    }
    else if (A.found.size() > 1)
        sub = L"Found " + std::to_wstring(A.found.size()) + L" copies of the game - click Change to pick a different one.";

    if (A.installed)
        SetStatus(L"jliggs is already installed - Reinstall updates it to this version.", kGold, sub, subC);
    else
        SetStatus(L"The Witcher 3 found - ready to install.", kGold, sub, subC);
    RefreshButtons();
}

static void SetNoGame(const std::wstring& why)
{
    Log(L"No game folder: " + why);
    SaveLog();
    A.game.clear();
    A.installed = false;
    A.mode = Mode::NoGame;
    A.showProgress = false;
    SetStatus(why, kGold, L"Click Browse for Game, or drag the game folder (or witcher3.exe) onto this window.", kGrey);
    RefreshButtons();
}

static void StartScanUI()
{
    A.game.clear();
    A.mode = Mode::Scanning;
    A.showProgress = false;
    SetStatus(L"Searching your drives for The Witcher 3...", kGold, L"", kGrey);
    Log(L"Quick search found nothing - searching all drives");
    RefreshButtons();
    StartDriveScan(A.hwnd);
}

// Takes any path the user gave us (picked, dropped) and turns it into the game folder.
static void UseUserPath(const fs::path& picked)
{
    if (picked.empty()) return;
    Log(L"User picked: " + picked.wstring());

    if (IsLockedStoreInstall(picked))
    {
        SetStatus(L"That's the Microsoft Store / Game Pass version.", kRed,
                  L"Windows locks that folder, so script mods can't be installed there. Use the Steam, GOG or Epic version.", kGrey);
        return;
    }

    fs::path g = ResolveGameDir(picked);
    if (g.empty())
    {
        SetStatus(L"Couldn't find The Witcher 3 in that folder.", kRed,
                  L"Pick the game's main folder - the one that contains \"bin\", \"content\" and \"Mods\".", kGrey);
        return;
    }
    if (IsLockedStoreInstall(g))
    {
        SetStatus(L"That's the Microsoft Store / Game Pass version.", kRed,
                  L"Windows locks that folder, so script mods can't be installed there.", kGrey);
        return;
    }
    SetGame(g);
}

static void DoBrowse()
{
    fs::path picked = BrowseForFolder(A.hwnd);
    if (picked.empty()) return;
    UseUserPath(picked);
}

static void ShowChangeMenu()
{
    enum { ID_BROWSE = 1, ID_SCAN = 2, ID_FIRST = 100 };
    HMENU m = CreatePopupMenu();
    for (size_t i = 0; i < A.found.size() && i < 20; ++i)
    {
        UINT flags = MF_STRING;
        if (_wcsicmp(A.found[i].c_str(), A.game.c_str()) == 0) flags |= MF_CHECKED;
        std::wstring label = A.found[i].wstring();
        if (!IsNextGen(A.found[i])) label += L"   (old version)";
        AppendMenuW(m, flags, ID_FIRST + i, label.c_str());
    }
    if (!A.found.empty()) AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, ID_BROWSE, L"Browse for the game folder...");
    AppendMenuW(m, MF_STRING, ID_SCAN, L"Search all my drives");

    POINT pt = { (LONG)(A.change.r.X * A.scale), (LONG)((A.change.r.Y + A.change.r.Height + 2.f) * A.scale) };
    ClientToScreen(A.hwnd, &pt);
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_LEFTALIGN, pt.x, pt.y, 0, A.hwnd, nullptr);
    DestroyMenu(m);

    if (cmd == ID_BROWSE) DoBrowse();
    else if (cmd == ID_SCAN) StartScanUI();
    else if (cmd >= ID_FIRST && (size_t)(cmd - ID_FIRST) < A.found.size()) SetGame(A.found[cmd - ID_FIRST]);
}

static fs::path ScriptPath()  { return A.game / L"Mods" / kModFolder / kScriptRel; }
static fs::path XmlPath()     { return A.game / kMenuRel / kXmlName; }
static fs::path ListPath(const wchar_t* n) { return A.game / kMenuRel / n; }

static bool StepNotRunning(std::wstring& e)
{
    if (IsGameRunning()) { e = L"The Witcher 3 is running - close it, then try again."; return false; }
    return true;
}

// Next-gen can disable mods in Documents\The Witcher 3\mods.settings.
// If ours is switched off there, switch it back on.
static bool EnsureModEnabled(std::wstring&)
{
    fs::path f = DocumentsDir() / L"The Witcher 3\\mods.settings";
    if (!FileExists(f)) { Log(L"  mods.settings: not present (fine)"); return true; }

    std::wstring t; Enc enc;
    if (!ReadText(f, t, enc)) { Log(L"  mods.settings: couldn't read (skipped)"); return true; }

    std::wstring section = L"[" + std::wstring(kModFolder) + L"]";
    auto lines = SplitLines(t);
    bool inOurs = false, changed = false;
    for (auto& l : lines)
    {
        std::wstring tl = Trim(l);
        if (!tl.empty() && tl[0] == L'[') { inOurs = _wcsicmp(tl.c_str(), section.c_str()) == 0; continue; }
        if (inOurs && _wcsnicmp(tl.c_str(), L"Enabled", 7) == 0)
        {
            size_t eq = tl.find(L'=');
            if (eq != std::wstring::npos)
            {
                std::wstring v = Lower(Trim(tl.substr(eq + 1)));
                // the game writes true/false (older versions 1/0)
                if (v == L"0") { l = L"Enabled=1"; changed = true; }
                else if (v == L"false" || v == L"no" || v == L"off") { l = L"Enabled=true"; changed = true; }
            }
        }
    }
    if (!changed) { Log(L"  mods.settings: mod already enabled"); return true; }

    std::wstring out;
    for (size_t i = 0; i < lines.size(); ++i) { if (i) out += L"\r\n"; out += lines[i]; }

    DWORD attr = GetFileAttributesW(f.c_str());
    bool ok = WriteText(f, out, enc);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY))
        SetFileAttributesW(f.c_str(), attr);

    if (ok)
    {
        Log(L"  mods.settings: mod was disabled - switched it back on");
        A.lastInstallNote = L"The mod was switched off in mods.settings - it's switched back on now.";
        return true;
    }

    // Not fatal: the mod is installed, the user just has to flip one switch.
    Log(L"  mods.settings: couldn't save (" + IoErrorText(gLastIoError) + L") - " + f.wstring());
    A.lastInstallNote = L"Turn it on: in Documents\\The Witcher 3\\mods.settings set Enabled=true under [" + std::wstring(kModFolder) + L"].";
    return true;
}

static void BuildInstallSteps()
{
    A.steps.clear();
    A.steps.push_back({ L"Checking the game isn't running...", StepNotRunning });

    A.steps.push_back({ L"Checking the game folder...", [](std::wstring& e)
    {
        if (!IsGameDir(A.game)) { e = L"The game folder looks incomplete - pick it again with Change."; return false; }
        if (IsLockedStoreInstall(A.game)) { e = L"Store / Game Pass installs are locked by Windows."; return false; }

        // make sure we can actually write there
        std::error_code ec;
        fs::create_directories(A.game / L"Mods", ec);
        fs::path probe = A.game / L"Mods" / L".jliggs_write_test";
        if (!WriteAllBytes(probe, "ok"))
        {
            e = IsElevated() ? L"Can't write to the game folder. Is the drive read-only or disconnected?"
                             : L"Windows blocked writing to the game folder. Restart the installer and click Yes on the admin prompt.";
            return false;
        }
        fs::remove(probe, ec);
        return true;
    } });

    A.steps.push_back({ L"Removing old or misplaced copies...", [](std::wstring&)
    {
        int n = RemoveStrayCopies(A.game);
        if (n > 0) A.lastInstallNote = L"Removed " + std::to_wstring(n) + L" old copy(ies) that would have broken the scripts.";
        return true;
    } });

    A.steps.push_back({ L"Creating the mod folder...", [](std::wstring& e)
    {
        std::error_code ec;
        fs::path modDir = A.game / L"Mods" / kModFolder;
        if (!RemoveTree(modDir)) { e = L"Couldn't replace the old mod folder - is a file from it open?"; return false; }
        fs::create_directories(ScriptPath().parent_path(), ec);
        if (ec) { e = L"Couldn't create the mod folder."; return false; }
        return true;
    } });

    A.steps.push_back({ L"Writing the cheat script...", [](std::wstring& e)
    {
        if (!WriteAllBytes(ScriptPath(), ScriptBytes())) { e = L"Couldn't write the cheat script - " + IoErrorText(gLastIoError) + L"."; return false; }
        return true;
    } });

    A.steps.push_back({ L"Writing the cheat menu...", [](std::wstring& e)
    {
        if (!WriteAllBytes(XmlPath(), XmlBytes())) { e = L"Couldn't write the menu file - " + IoErrorText(gLastIoError) + L"."; return false; }
        return true;
    } });

    A.steps.push_back({ L"Registering the menu (DX11)...", [](std::wstring& e)
    {
        if (AddListLine(ListPath(L"dx11filelist.txt")) == ListResult::Failed) { e = L"Couldn't edit dx11filelist.txt."; return false; }
        return true;
    } });

    A.steps.push_back({ L"Registering the menu (DX12)...", [](std::wstring& e)
    {
        if (AddListLine(ListPath(L"dx12filelist.txt")) == ListResult::Failed) { e = L"Couldn't edit dx12filelist.txt."; return false; }
        return true;
    } });

    A.steps.push_back({ L"Making sure the mod is enabled...", EnsureModEnabled });

    A.steps.push_back({ L"Switching every cheat off to start...", [](std::wstring&)
    {
        if (!A.freshInstall)
        {
            Log(L"  update - keeping the player's current cheat settings");
            return true;
        }
        // first install: write every cheat as OFF into the game's settings (DX11 + DX12)
        fs::path docs = DocumentsDir() / L"The Witcher 3";
        bool ok1 = SetIniSection(docs / L"user.settings", L"JustinCheats", kDefaultSettings);
        bool ok2 = SetIniSection(docs / L"dx12user.settings", L"JustinCheats", kDefaultSettings);
        Log(std::wstring(L"  fresh install - all cheats set to off: ") + ((ok1 && ok2) ? L"yes" : L"partly (couldn't write a settings file)"));
        return true;
    } });

    A.steps.push_back({ L"Checking everything...", [](std::wstring& e)
    {
        std::error_code ec;
        std::string a, b;
        if (!ReadAllBytes(ScriptPath(), a) || a != ScriptBytes()) { e = L"The cheat script didn't save correctly - try again."; return false; }
        if (!ReadAllBytes(XmlPath(), b) || b != XmlBytes()) { e = L"The menu file didn't save correctly - try again."; return false; }

        // Some game versions don't have dx11filelist.txt / dx12filelist.txt and
        // load every menu XML in the folder on their own - that's fine.
        // If a list does exist, it must contain our line.
        for (const wchar_t* n : { L"dx11filelist.txt", L"dx12filelist.txt" })
        {
            fs::path lp = ListPath(n);
            if (fs::exists(lp, ec) && !ListHasLine(lp))
            {
                e = std::wstring(L"Couldn't add the menu to ") + n + L".";
                return false;
            }
        }
        return true;
    } });
}

static void BuildUninstallSteps()
{
    A.steps.clear();
    A.steps.push_back({ L"Checking the game isn't running...", StepNotRunning });

    A.steps.push_back({ L"Removing the mod folder...", [](std::wstring& e)
    {
        if (!RemoveTree(A.game / L"Mods" / kModFolder)) { e = L"Couldn't remove the mod folder - is a file from it open?"; return false; }
        return true;
    } });

    A.steps.push_back({ L"Removing any other copies...", [](std::wstring&)
    {
        RemoveStrayCopies(A.game);
        return true;
    } });

    A.steps.push_back({ L"Removing the cheat menu...", [](std::wstring& e)
    {
        if (!RemoveFileSafe(XmlPath())) { e = L"Couldn't remove the menu file."; return false; }
        return true;
    } });

    A.steps.push_back({ L"Cleaning dx11filelist.txt...", [](std::wstring& e)
    {
        if (!RemoveListLine(ListPath(L"dx11filelist.txt"))) { e = L"Couldn't edit dx11filelist.txt."; return false; }
        return true;
    } });

    A.steps.push_back({ L"Cleaning dx12filelist.txt...", [](std::wstring& e)
    {
        if (!RemoveListLine(ListPath(L"dx12filelist.txt"))) { e = L"Couldn't edit dx12filelist.txt."; return false; }
        return true;
    } });

    A.steps.push_back({ L"Clearing saved cheat settings...", [](std::wstring&)
    {
        fs::path docs = DocumentsDir() / L"The Witcher 3";
        bool c1 = false, c2 = false, c3 = false;
        RemoveIniSection(docs / L"user.settings", L"JustinCheats", c1);
        RemoveIniSection(docs / L"dx12user.settings", L"JustinCheats", c2);
        RemoveIniSection(docs / L"mods.settings", kModFolder, c3);
        Log(std::wstring(L"  settings cleaned: user=") + (c1 ? L"yes" : L"no") + L" dx12user=" + (c2 ? L"yes" : L"no") + L" mods=" + (c3 ? L"yes" : L"no"));
        return true;
    } });
}

static void StartWork(bool uninstall)
{
    if (A.game.empty()) return;
    A.workIsUninstall = uninstall;
    A.freshInstall = !uninstall && !A.installed;
    A.lastInstallNote.clear();
    Log(uninstall ? L"--- Uninstall started ---" : L"--- Install started ---");
    StopDriveScan();
    A.modeBeforeWork = A.mode;
    if (uninstall) BuildUninstallSteps(); else BuildInstallSteps();
    A.stepIdx = 0;
    A.mode = Mode::Working;
    A.showProgress = true;
    A.progress = A.progressTarget = 0.f;
    A.nextStepTick = GetTickCount() + 250;
    SetStatus(A.steps[0].label, kGold);
    RefreshButtons();
}

static void FinishWork()
{
    Log(A.workIsUninstall ? L"--- Uninstall finished ---" : L"--- Install finished ---");
    A.showProgress = false;
    if (A.workIsUninstall)
    {
        A.installed = false;
        A.mode = Mode::Ready;
        SetStatus(L"Uninstalled - everything was removed.", kGreen, L"Click Install any time to put it back.", kGrey);
    }
    else
    {
        A.installed = true;
        A.mode = Mode::Done;
        std::wstring note = A.lastInstallNote;
        if (!A.conflicts.empty())
            note = L"Heads up: " + A.conflicts[0] + L" changes the same game code - if you get a script error, disable it.";
        if (note.empty()) note = L"Click Launch Game to play.";
        SetStatus(L"Installed!", kGreen, note, A.conflicts.empty() ? kGrey : kRed);
    }
    RefreshButtons();
    SaveLog();
}

static void TickWork()
{
    if (A.mode != Mode::Working) return;
    if (GetTickCount() < A.nextStepTick) return;

    std::wstring err;
    Step& s = A.steps[A.stepIdx];
    bool ok = s.fn(err);
    Log(L"  " + s.label + (ok ? L" OK" : L" FAILED: " + err));
    if (!ok)
    {
        SaveLog();
        A.mode = Mode::Error;
        SetStatus(err, kRed, L"Nothing else was changed. Fix that and click Try Again.", kGrey);
        RefreshButtons();
        return;
    }

    ++A.stepIdx;
    A.progressTarget = (float)A.stepIdx / (float)A.steps.size();

    if (A.stepIdx >= A.steps.size())
    {
        FinishWork();
        return;
    }

    SetStatus(A.steps[A.stepIdx].label, kGold);
    A.nextStepTick = GetTickCount() + 260;
}

static void OnClick(Btn* b)
{
    if (b == &A.close)
    {
        if (A.mode != Mode::Working) DestroyWindow(A.hwnd);
        return;
    }
    if (b == &A.minimize)
    {
        ShowWindow(A.hwnd, SW_MINIMIZE);
        return;
    }
    if (b == &A.change)
    {
        ShowChangeMenu();
        return;
    }
    if (b == &A.report)
    {
        bool saved = SaveLog();
        bool copied = CopyToClipboard(A.hwnd, gLog);
        std::wstring where = saved ? L"Also saved to your Desktop as jliggs_install_log.txt." : L"";
        if (A.mode == Mode::Done)
            SetStatus(L"Installed!", kGreen, copied ? L"Report copied - paste it when asking for help. " + where : where, kGreen);
        else
            SetStatus(copied ? L"Report copied to the clipboard." : L"Couldn't copy the report.", copied ? kGreen : kRed, where, kGrey);
        return;
    }
    if (b == &A.scanLink)
    {
        StartScanUI();
        return;
    }
    if (b == &A.uninstall)
    {
        if (A.uninstallArmedAt != 0) { A.uninstallArmedAt = 0; StartWork(true); }
        else A.uninstallArmedAt = GetTickCount();
        return;
    }
    if (b == &A.install)
    {
        switch (A.mode)
        {
        case Mode::NoGame:
        case Mode::Scanning:  DoBrowse(); break;
        case Mode::Ready:
        case Mode::Installed: StartWork(false); break;
        case Mode::Error:     StartWork(A.workIsUninstall); break;
        case Mode::Done:
            if (LaunchGame(A.game))
                SetStatus(L"Installed!", kGreen, L"Launching The Witcher 3...  Have fun!", kGreen);
            else
                SetStatus(L"Installed!", kGreen, L"Couldn't start the game from here - start it the usual way.", kRed);
            break;
        default: break;
        }
    }
}

//=====================================================================
// Animation tick
//=====================================================================

static void Tick()
{
    // fade in
    if (A.fade < 1.f) A.fade = std::min(1.f, A.fade + 0.07f);

    // button hover animation
    Btn* all[] = { &A.install, &A.change, &A.close, &A.minimize, &A.uninstall, &A.scanLink, &A.report };
    for (Btn* b : all)
    {
        float target = (b->hover && b->enabled && b->visible) ? 1.f : 0.f;
        b->anim += (target - b->anim) * 0.2f;
    }

    // uninstall confirm timeout
    if (A.uninstallArmedAt && GetTickCount() - A.uninstallArmedAt > 3500) A.uninstallArmedAt = 0;

    // progress easing
    A.progress += (A.progressTarget - A.progress) * 0.18f;

    // embers
    if (A.embers.size() < 70 && Rand(0.f, 1.f) < 0.55f)
    {
        Ember e;
        e.x = Rand(BL + 20.f, BR - 20.f);
        e.y = Rand(BB - 30.f, BB - 4.f);
        e.vx = Rand(-0.15f, 0.15f);
        e.vy = Rand(-1.3f, -0.45f);
        e.life = 0.f;
        e.maxLife = Rand(90.f, 220.f);
        e.size = Rand(1.2f, 2.8f);
        e.phase = Rand(0.f, 6.28f);
        A.embers.push_back(e);
    }
    for (auto& e : A.embers)
    {
        e.life += 1.f;
        e.x += e.vx + sinf(e.life * 0.05f + e.phase) * 0.25f;
        e.y += e.vy;
    }
    A.embers.erase(std::remove_if(A.embers.begin(), A.embers.end(),
        [](const Ember& e) { return e.life >= e.maxLife || e.y < BT - 40.f; }), A.embers.end());

    if (A.mode == Mode::Scanning)
    {
        std::lock_guard<std::mutex> lk(gScan.m);
        A.sub = L"Looking in " + gScan.current;
        A.subColor = kGrey;
    }

    TickWork();
}

//=====================================================================
// Window
//=====================================================================

static void LayoutButtons()
{
    A.install.r   = RectF(175.f, 371.f, 270.f, 46.f);
    A.change.r    = RectF(488.f, 279.f, 66.f, 22.f);
    A.close.r     = RectF(560.f, 86.f, 22.f, 22.f);
    A.minimize.r  = RectF(534.f, 86.f, 22.f, 22.f);
    A.uninstall.r = RectF(48.f, 424.f, 160.f, 18.f);
    A.scanLink.r  = RectF(48.f, 424.f, 160.f, 18.f);
    A.scanLink.visible = false;
    A.report.r    = RectF(232.f, 424.f, 156.f, 18.f);
}

static Btn* HitButton(float x, float y)
{
    Btn* order[] = { &A.close, &A.minimize, &A.change, &A.install, &A.uninstall, &A.scanLink, &A.report };
    for (Btn* b : order)
        if (b->visible && b->enabled && b->r.Contains(x, y)) return b;
    return nullptr;
}

static void CreateBackBuffer()
{
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = A.pw;
    bi.bmiHeader.biHeight = -A.ph;          // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    HDC screen = GetDC(nullptr);
    A.memDC = CreateCompatibleDC(screen);
    A.dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &A.bits, nullptr, 0);
    A.oldBmp = (HBITMAP)SelectObject(A.memDC, A.dib);
    ReleaseDC(nullptr, screen);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_TIMER:
        Tick();
        Render();
        return 0;

    case WM_MOUSEMOVE:
    {
        float x = GET_X_LPARAM(lp) / A.scale, y = GET_Y_LPARAM(lp) / A.scale;
        Btn* hit = HitButton(x, y);
        Btn* all[] = { &A.install, &A.change, &A.close, &A.minimize, &A.uninstall, &A.scanLink, &A.report };
        for (Btn* b : all) b->hover = (b == hit);
        if (!A.tracking)
        {
            TRACKMOUSEEVENT tme{};
            tme.cbSize = sizeof(tme);
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hwnd;
            TrackMouseEvent(&tme);
            A.tracking = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
    {
        Btn* all[] = { &A.install, &A.change, &A.close, &A.minimize, &A.uninstall, &A.scanLink, &A.report };
        for (Btn* b : all) b->hover = false;
        A.tracking = false;
        return 0;
    }

    case WM_LBUTTONDOWN:
    {
        float x = GET_X_LPARAM(lp) / A.scale, y = GET_Y_LPARAM(lp) / A.scale;
        Btn* hit = HitButton(x, y);
        if (hit)
        {
            A.pressed = hit;
            hit->down = true;
            hit->hover = true;
            SetCapture(hwnd);
        }
        else
        {
            ReleaseCapture();
            SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);   // drag the window
        }
        return 0;
    }

    case WM_LBUTTONUP:
    {
        if (A.pressed)
        {
            Btn* b = A.pressed;
            A.pressed = nullptr;
            ReleaseCapture();
            b->down = false;
            float x = GET_X_LPARAM(lp) / A.scale, y = GET_Y_LPARAM(lp) / A.scale;
            if (b->r.Contains(x, y)) OnClick(b);
        }
        return 0;
    }

    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT)
        {
            bool overBtn = A.install.hover || A.change.hover || A.close.hover || A.minimize.hover || A.uninstall.hover || A.scanLink.hover || A.report.hover;
            SetCursor(LoadCursor(nullptr, overBtn ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;

    case WM_DROPFILES:
    {
        HDROP drop = (HDROP)wp;
        wchar_t path[MAX_PATH * 2] = {};
        if (DragQueryFileW(drop, 0, path, (UINT)std::size(path)) && A.mode != Mode::Working)
            UseUserPath(fs::path(path));
        DragFinish(drop);
        SetForegroundWindow(hwnd);
        return 0;
    }

    case WM_APP_SCANDONE:
    {
        if (gScan.th.joinable()) gScan.th.join();
        if (A.mode != Mode::Scanning) return 0;
        fs::path hit;
        {
            std::lock_guard<std::mutex> lk(gScan.m);
            hit = gScan.found;
        }
        if (!hit.empty()) SetGame(hit);
        else SetNoGame(L"Couldn't find The Witcher 3 on your drives.");
        return 0;
    }

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE && A.mode != Mode::Working) { DestroyWindow(hwnd); return 0; }
        if (wp == VK_RETURN && A.install.enabled) { OnClick(&A.install); return 0; }
        break;

    case WM_CLOSE:
        if (A.mode == Mode::Working) return 0;
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        StopDriveScan();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int)
{
    // Only one installer at a time - bring the existing one to the front.
    HANDLE instanceMutex = CreateMutexW(nullptr, FALSE, L"Local\\jliggsInstaller_SingleInstance");
    DWORD mutexErr = GetLastError();
    if (mutexErr == ERROR_ALREADY_EXISTS || mutexErr == ERROR_ACCESS_DENIED)
    {
        HWND other = FindWindowW(L"JliggsInstallerWnd", nullptr);
        if (other)
        {
            ShowWindow(other, SW_RESTORE);
            SetForegroundWindow(other);
        }
        if (instanceMutex) CloseHandle(instanceMutex);
        return 0;
    }

    // Needs admin rights to write into game folders under Program Files.
    if (!IsElevated())
    {
        if (instanceMutex) { CloseHandle(instanceMutex); instanceMutex = nullptr; }
        if (RelaunchElevated()) return 0;
        instanceMutex = CreateMutexW(nullptr, FALSE, L"Local\\jliggsInstaller_SingleInstance");
    }

    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    GdiplusStartupInput gsi;
    ULONG_PTR gdipToken = 0;
    GdiplusStartup(&gdipToken, &gsi, nullptr);

    A.scale = GetDpiForSystem() / 96.f;
    A.pw = (int)ceilf(W * A.scale);
    A.ph = (int)ceilf(H * A.scale);
    A.startTick = GetTickCount();

    CreateFonts();
    CreateBackBuffer();
    BuildStaticLayer();
    LayoutButtons();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APPICON), IMAGE_ICON,
                                 GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR);
    wc.hIconSm = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APPICON), IMAGE_ICON,
                                   GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    if (!wc.hIcon)   wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    if (!wc.hIconSm) wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = L"JliggsInstallerWnd";
    RegisterClassExW(&wc);

    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int x = work.left + ((work.right - work.left) - A.pw) / 2;
    int y = work.top + ((work.bottom - work.top) - A.ph) / 2;

    A.hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_APPWINDOW, wc.lpszClassName, L"jliggs Installer",
                             WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
                             x, y, A.pw, A.ph, nullptr, nullptr, hInst, nullptr);

    // let Explorer drop folders onto us even though we run as admin
    DragAcceptFiles(A.hwnd, TRUE);
    ChangeWindowMessageFilterEx(A.hwnd, WM_DROPFILES, MSGFLT_ALLOW, nullptr);
    ChangeWindowMessageFilterEx(A.hwnd, WM_COPYDATA, MSGFLT_ALLOW, nullptr);
    ChangeWindowMessageFilterEx(A.hwnd, 0x0049 /* WM_COPYGLOBALDATA */, MSGFLT_ALLOW, nullptr);

    {
        SYSTEMTIME st;
        GetLocalTime(&st);
        wchar_t date[64];
        std::swprintf(date, 64, L"%04u-%02u-%02u", (unsigned)st.wYear, (unsigned)st.wMonth, (unsigned)st.wDay);
        gLog = L"jliggs Installer v" + std::wstring(kInstallerVersion) + L" - install log\r\n";
        gLog += L"Date: " + std::wstring(date) + L"   Windows " + WindowsVersionString() + L"   Admin: " + (IsElevated() ? L"yes" : L"NO") + L"\r\n";
        gLog += L"Build: " + std::wstring(kVersionText) + L"\r\n\r\n";
    }

    // 1) quick search of the usual places
    A.found = FindAllGameDirs();
    Log(L"Quick search found " + std::to_wstring(A.found.size()) + L" install(s)");
    for (auto& f : A.found) Log(L"  candidate: " + f.wstring());
    if (!A.found.empty())
        SetGame(A.found.front());
    else
        StartScanUI();   // 2) nothing in the usual places - search the drives

    Render();
    ShowWindow(A.hwnd, SW_SHOW);
    SetForegroundWindow(A.hwnd);
    SetTimer(A.hwnd, 1, 16, nullptr);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    if (instanceMutex) CloseHandle(instanceMutex);

    delete A.staticLayer;
    delete A.bodyRegion;
    DeleteFonts();
    SelectObject(A.memDC, A.oldBmp);
    DeleteObject(A.dib);
    DeleteDC(A.memDC);

    GdiplusShutdown(gdipToken);
    CoUninitialize();
    return 0;
}
