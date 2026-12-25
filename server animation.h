#pragma once

class AimPlayer;
class LagRecord;

enum PlayerAnimEvent_t
{
	PLAYERANIMEVENT_FIRE_GUN_PRIMARY = 0,
	PLAYERANIMEVENT_FIRE_GUN_PRIMARY_OPT, // an optional primary attack for variation in animation. For example, the knife toggles between left AND right slash animations.
	PLAYERANIMEVENT_FIRE_GUN_PRIMARY_SPECIAL1,
	PLAYERANIMEVENT_FIRE_GUN_PRIMARY_OPT_SPECIAL1, // an optional primary special attack for variation in animation.
	PLAYERANIMEVENT_FIRE_GUN_SECONDARY,
	PLAYERANIMEVENT_FIRE_GUN_SECONDARY_SPECIAL1,
	PLAYERANIMEVENT_GRENADE_PULL_PIN,
	PLAYERANIMEVENT_THROW_GRENADE,
	PLAYERANIMEVENT_JUMP,
	PLAYERANIMEVENT_RELOAD,
	PLAYERANIMEVENT_RELOAD_START,	///< w_model partial reload for shotguns
	PLAYERANIMEVENT_RELOAD_LOOP,	///< w_model partial reload for shotguns
	PLAYERANIMEVENT_RELOAD_END,		///< w_model partial reload for shotguns
	PLAYERANIMEVENT_CLEAR_FIRING,	///< clear animations on the firing layer
	PLAYERANIMEVENT_DEPLOY,			///< Used to play deploy animations on third person models.
	PLAYERANIMEVENT_SILENCER_ATTACH,
	PLAYERANIMEVENT_SILENCER_DETACH,

	// new events
	PLAYERANIMEVENT_THROW_GRENADE_UNDERHAND,
	PLAYERANIMEVENT_CATCH_WEAPON,
	PLAYERANIMEVENT_COUNT
};

class ServerAnimations
{
public:
	void build_activity_modifiers( CCSGOPlayerAnimState* state );
	void SetLayerSequence( CCSGOPlayerAnimState* state, C_AnimationLayer* layer, int sequence );
	int SelectSequenceFromActMods( int32_t activity );

public:
	void HandleWeapons( CCSGOPlayerAnimState* pAnimState, C_AnimationLayer* pLayers, int viewmodel_act );
	void DoAnimationEvent( CCSGOPlayerAnimState* pState, int animEvent, C_AnimationLayer* pLayers );
	void DoPreAnimation( CCSGOPlayerAnimState& pred_state, CUserCmd* cmd, int viewmodel_act, bool jumping, bool apply_data );
	void OnSetupWeaponAction( CCSGOPlayerAnimState* pState );
public:
	std::pair<CCSGOPlayerAnimState, C_AnimationLayer*> PredictAnimationState( Player* player, ang_t viewangles );

public:
	float GetPredFeetRange();
	void SimulateFeetYaw( CCSGOPlayerAnimState* animstate, float lby, float eye_yaw, float& custom_feet_yaw );
	float m_fake_feet_yaw;
	int m_viewmodel_act;
	std::vector<uint16_t> m_act_mods;
	BoneArray* local_matrix;
	BoneArray* local_render_matrix;
	vec3_t last_render_setup;
	int local_render_generation;
	bool should_override_order;

public:
	// local listen-server ground truth compare.
	struct CompareSnapshot_t
	{
		bool   m_valid;
		float  m_time;
		int    m_frame;
		vec3_t m_origin;
		float  m_eye_yaw;
		float  m_foot_yaw;
		bool   m_has_bones;
		vec3_t m_bone_origin[ 16 ];
	};

	struct CompareStats_t
	{
		unsigned int m_n;
		unsigned int m_eye10;
		unsigned int m_foot10;
		unsigned int m_bones;
		float        m_sum_eye;
		float        m_sum_foot;
		float        m_sum_head;
		float        m_sum_bone;
	};

	static constexpr int kCompareSnapshots = 64;
	static constexpr int kComparePlayers = 64;

public:
	void OnServerAnimUpdate( void* state );
	void OnServerSetupBones( void* ent, BoneArray* out );
	void LogCompare( AimPlayer* data, LagRecord* record );
	void ResetCompare();

	CompareSnapshot_t m_compare_snap[ kComparePlayers ][ kCompareSnapshots ];
	CompareStats_t    m_compare_stats[ kComparePlayers ];
	int               m_compare_head[ kComparePlayers ];
	void*             m_compare_players[ kComparePlayers + 1 ];
	std::ofstream     m_compare_file;
	bool              m_compare_open;
	unsigned int      m_compare_lines;
	unsigned int      m_compare_unmatched;
};

extern ServerAnimations g_server_animations;