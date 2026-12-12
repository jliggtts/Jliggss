/***********************************************************************/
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

	// Infinite crossbow bolts / Like a Boss use the game's own debug facts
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
		JC_Msg( "that weather isn't available in this region" );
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
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));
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
	thePlayer.inv.SingletonItemSetAmmo(arr[0], thePlayer.inv.SingletonItemGetMaxAmmo(arr[0]));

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
	GetWitcherPlayer().AddCraftingSchematic('Lynx Pants 1 schematic');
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

function JC_Cmd_addrecipesoils()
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
