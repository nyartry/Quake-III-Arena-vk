/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
//

/*****************************************************************************
 * name:		ai_main.h
 *
 * desc:		Quake3 bot AI
 *
 * $Archive: /source/code/botai/ai_chat.c $
 *
 *****************************************************************************/

#define CTF

#define MAX_ITEMS					256


 //ボットフラグ

#define BFL_STRAFERIGHT				1	//右にストラフ
#define BFL_ATTACKED				2	//ボットが最後のAIフレームを攻撃しました
#define BFL_ATTACKJUMPED			4	//攻撃の最後のフレームでボットがジャンプしました
#define BFL_AIMATENEMY				8	//このフレームで敵を狙ったボット
#define BFL_AVOIDRIGHT				16	//右に行くことで障害物を避けてください
#define BFL_IDEALVIEWSET			32	//ボットには理想的な視野角が設定されています
#define BFL_FIGHTSUICIDAL			64	//ボットは自殺の戦いにあります


//長期的な目標の種類

#define LTG_TEAMHELP				1	//チームメイトを助ける
#define LTG_TEAMACCOMPANY			2	//チームメイトに同行
#define LTG_DEFENDKEYAREA			3	//重要な領域を守る
#define LTG_GETFLAG					4	//敵の旗を手に入れよう
#define LTG_RUSHBASE				5	//基地に急いで
#define LTG_RETURNFLAG				6	//フラグを返す
#define LTG_CAMP					7	//どこかにキャンプ
#define LTG_CAMPORDER				8	//どこかにキャンプするように命じられた
#define LTG_PATROL					9	//パトロール
#define LTG_GETITEM					10	//アイテムを入手
#define LTG_KILL					11	//誰かを殺す
#define LTG_HARVEST					12	//頭蓋骨を収穫する
#define LTG_ATTACKENEMYBASE			13	//敵の基地を攻撃する
#define LTG_MAKELOVE_UNDER			14
#define LTG_MAKELOVE_ONTOP			15


//いくつかの目標の献身的な時間

#define TEAM_HELP_TIME				60	//1分間のチームプレイヘルプ時間
#define TEAM_ACCOMPANY_TIME			600	//10分のチームプレーが時間に伴う
#define TEAM_DEFENDKEYAREA_TIME		600	//10分ctf防御ベースタイム
#define TEAM_CAMP_TIME				600	//キャンプ時間10分
#define TEAM_PATROL_TIME			600	//10分の巡視時間
#define TEAM_LEAD_TIME				600	//リードして10分
#define TEAM_GETITEM_TIME			60	//1分
#define	TEAM_KILL_SOMEONE			180	//誰かを殺すために3分
#define TEAM_ATTACKENEMYBASE_TIME	600	//10分
#define TEAM_HARVEST_TIME			120	//2分
#define CTF_GETFLAG_TIME			600	//10分ctf取得フラグ時間
#define CTF_RUSHBASE_TIME			120	//2分ctfラッシュベースタイム
#define CTF_RETURNFLAG_TIME			180	//旗を返すのに3分
#define CTF_ROAM_TIME				60	//1分のctfローミング時間


//パトロールフラグ

#define PATROL_LOOP					1
#define PATROL_REVERSE				2
#define PATROL_BACK					4


//チームプレイタスクの設定

#define TEAMTP_DEFENDER				1
#define TEAMTP_ATTACKER				2


//CTF戦略

#define CTFS_AGRESSIVE				1


//aasファイルヘッダーからコピー

#define PRESENCE_NONE				1
#define PRESENCE_NORMAL				2
#define PRESENCE_CROUCH				4

#define MAX_PROXMINES				64


//チェックポイント

typedef struct bot_waypoint_s
{
	int inuse;
	char name[32];
	bot_goal_t goal;
	struct bot_waypoint_s* next, * prev;
} bot_waypoint_t;

#define MAX_ACTIVATESTACK		8
#define MAX_ACTIVATEAREAS		32

typedef struct bot_activategoal_s
{
	int inuse;
	bot_goal_t goal;						//起動する目標（ボタンなど）
	float time;								//何かを活性化する時間
	float start_time;						//何かをアクティブにし始める時間
	float justused_time;					//目標が使用された時間
	int shoot;								//ボットがアクティブ化するために撃たなければならない場合はtrue
	int weapon;								//アクティベーションに使用する武器
	vec3_t target;							//何かを活性化するために撃つターゲット
	vec3_t origin;							//アクティブにするブロッキングエンティティの起点
	int areas[MAX_ACTIVATEAREAS];			//ブロックエンティティによって無効にされたルーティングエリア
	int numareas;							//無効になっているルーティングエリアの数
	int areasdisabled;						//エリアがルーティングに対して無効になっている場合はtrue
	struct bot_activategoal_s* next;		//スタック上の次のアクティブ化ゴール
} bot_activategoal_t;

//ボットの状態
typedef struct bot_state_s
{
	int inuse;										//この状態がボットクライアントによって使用されている場合はtrue
	int botthink_residual;							//ボットの残余は考えています
	int client;										//ボットのクライアント番号
	int entitynum;									//ボットのエンティティ番号
	playerState_t cur_ps;							//現在のプレーヤーの状態
	int last_eFlags;								//最後のpsフラグ
	usercmd_t lastucmd;								//最後のフレームからのusercmd
	int entityeventTime[1024];						//最後のエンティティイベント時間

	bot_settings_t settings;						//いくつかのボット設定
	int (*ainode)(struct bot_state_s* bs);			//現在のAIノード
	float thinktime;								//ボットがこのフレームを考える時間
	vec3_t origin;									//ボットの起源
	vec3_t velocity;								//ボットの速度
	int presencetype;								//ボットのプレゼンスタイプ
	vec3_t eye;										//ボットの目の座標
	int areanum;									//ボットがいるエリアの数
	int inventory[MAX_ITEMS];						//ボットが持っているアイテム量の文字列
	int tfl;										//ボットが使用する旅行フラグ
	int flags;										//いくつかのフラグ
	int respawn_wait;								//再出現するまで待つ
	int lasthealth;									//ヘルス値前のフレーム
	int lastkilledplayer;							//最後に殺されたプレイヤー
	int lastkilledby;								//このボットを最後に殺したプレイヤー
	int botdeathtype;								//ボットの死のタイプ
	int enemydeathtype;								//敵の死のタイプ
	int botsuicide;									//ボットが自殺した場合はtrue
	int enemysuicide;								//ボットの敵が自殺した場合はtrue
	int setupcount;									//ボットがセットアップされたばかりの場合はtrue
	int map_restart;								//マップが再起動されているときにtrue
	int entergamechat;								//ボットがゲーム開始チャットを使用した場合はtrue
	int num_deaths;									//このボットが死んだ回数
	int num_kills;									//このボットのキル数
	int revenge_enemy;								//復讐の敵
	int revenge_kills;								//敵が行ったキルの数
	int lastframe_health;							//最後のフレームのヘルス値
	int lasthitcount;								//最後のフレームのヒット数
	int chatto;										//すべてまたはチームとチャット
	float walker;									//特徴的なウォーカー
	float ltime;									//ローカルボット時間
	float entergame_time;							//ボットがゲームに参加した時間
	float ltg_time;									//長期目標時間
	float nbg_time;									//近くのゴールタイム
	float respawn_time;								//ボットがリスポーンするのにかかる時間
	float respawnchat_time;							//ボットがリスポーン中にチャットを開始した時間
	float chase_time;								//ボットが敵を追いかける時間
	float enemyvisible_time;						//敵が最後に見えた時間
	float check_time;								//近くのアイテムをチェックする時間
	float stand_time;								//ボットが静止している時間
	float lastchat_time;							//ボットが最後にチャットを選択した時刻
	float kamikaze_time;							//カミカゼの使用状況を確認する時間
	float invulnerability_time;						//不死身の使用法をチェックする時間
	float standfindenemy_time;						//立ったまま敵を見つける時間
	float attackstrafe_time;						//ボットが1つのディレクトリでストレイフしている時間
	float attackcrouch_time;						//ボットがしゃがむのをやめる時間
	float attackchase_time;							//ボットが実際の攻撃中に追跡する時間
	float attackjump_time;							//攻撃中にボットがジャンプした時間
	float enemysight_time;							//敵に反応するまでの時間
	float enemydeath_time;							//敵が死んだ時間
	float enemyposition_time;						//敵の位置と速度が保存された時間
	float defendaway_time;							//防御しながら離れて
	float defendaway_range;							//防御エリアからの最大移動時間
	float rushbaseaway_time;						//基地に急ぐことから離れた時間
	float attackaway_time;							//敵の基地を攻撃することから離れた時間
	float harvestaway_time;							//収穫から離れた時間
	float ctfroam_time;								//ボットがctfでローミングしている時間
	float killedenemy_time;							//ボットが敵を殺した時間
	float arrive_time;								//到着時間（コンパニオン）
	float lastair_time;								//前回ボットに空気があったとき
	float teleport_time;							//前回ボットがテレポートしたとき
	float camp_time;								//前回キャンプ
	float camp_range;								//キャンプ範囲
	float weaponchange_time;						//ボットが武器を変更し始めた時間
	float firethrottlewait_time;					//待つ時間
	float firethrottleshoot_time;					//撮影する時間
	float notblocked_time;							//前回ボットがブロックされなかったとき
	float blockedbyavoidspot_time;					//回避スポットによってブロックされた時間
	float predictobstacles_time;					//前回ボットが障害物を予測したとき
	int predictobstacles_goalareanum;				//ボットが予測した最後のゴールareanum
	vec3_t aimtarget;
	vec3_t enemyvelocity;							//戦闘中の0.5秒前の敵の速度
	vec3_t enemyorigin;								//戦闘中の0.5秒前の敵の起源

	int kamikazebody;								//カミカゼボディ
	int proxmines[MAX_PROXMINES];
	int numproxmines;

	int character;									//ボットキャラクター
	int ms;											//ボットの状態を移動します
	int gs;											//ボットの目標状態
	int cs;											//ボットのチャット状態
	int ws;											//ボットの武器の状態

	int enemy;										//敵エンティティ番号
	int lastenemyareanum;							//敵がいた最後の到達可能エリア
	vec3_t lastenemyorigin;							//到達可能エリアでの敵の最後の起源
	int weaponnum;									//現在の武器番号
	vec3_t viewangles;								//現在の視野角
	vec3_t ideal_viewangles;						//理想的な視野角
	vec3_t viewanglespeed;

	int ltgtype;									//長期目標タイプ


	//チームの目標

	int teammate;									//このチームの目標に関与するチームメイト
	int decisionmaker;								//このゴールに行くことにしたプレーヤー
	int ordered;									//何かをするように命じられた場合はtrue
	float order_time;								//何かをするように命じられた時間
	int owndecision_time;							//ボットが独自の決定を下した時間
	bot_goal_t teamgoal;							//チームの目標
	bot_goal_t altroutegoal;						//代替ルートの目標
	float reachedaltroutegoal_time;					//ボットが代替ルートの目標に到達した時間
	float teammessage_time;							//ボットが行っていることをチームメイトにメッセージする時間
	float teamgoal_time;							//チームメイトを助けるのをやめる時間
	float teammatevisible_time;						//前回チームメイトが見えなかった
	int teamtaskpreference;							//チームタスクの好み


	//最後に注文したチームの目標

	int lastgoal_decisionmaker;
	int lastgoal_ltgtype;
	int lastgoal_teammate;
	bot_goal_t lastgoal_teamgoal;


	// 主要なチームメイトのために

	int lead_teammate;								//ボットがリードしているチームメイト
	bot_goal_t lead_teamgoal;						//リードしながらチームの目標
	float lead_time;								//誰かを導く時間
	float leadvisible_time;							//前回チームメイトが見えた時
	float leadmessage_time;							//前回メッセージがチームメイトに送信されたとき
	float leadbackup_time;							//チームメイトに向けてバックアップする時間


	char teamleader[32];							//チームリーダーのネット名
	float askteamleader_time;						//チームリーダーを求めた時間
	float becometeamleader_time;					//ボットがチームリーダーになる時間
	float teamgiveorders_time;						//チームオーダーを出す時間
	float lastflagcapture_time;						//前回フラグがキャプチャされたとき
	int numteammates;								//チームメイトの数
	int redflagstatus;								//0 = ベースにある、1 = ベースにない
	int blueflagstatus;								//0 = ベースにある、1 = ベースにない
	int neutralflagstatus;							//0 = 基地で、1 = 私たちのチームは旗を持っています、2 = 敵チームは旗を持っています、3 = 敵チームは旗を落としました
	int flagstatuschanged;							//フラグのステータスが変更されました
	int forceorders;								//注文を強制された場合はtrue
	int flagcarrier;								//敵の旗を持っているチームメイト
	int ctfstrategy;								//ctf戦略
	char subteam[32];								//サブチーム名
	float formation_dist;							//フォーメーションチームメイトの介在スペース
	char formation_teammate[16];					//ボットが相対的なポジショニングに使用するチームメイトのネット名
	float formation_angle;							//フォーメーションチームメイトに対する相対的な角度
	vec3_t formation_dir;							//フォーメーションが移動する方向
	vec3_t formation_origin;						//ボットが相対測位に使用する原点
	bot_goal_t formation_goal;						//フォーメーションゴール

	bot_activategoal_t* activatestack;				//スタックの最初のアクティブ化ゴール
	bot_activategoal_t activategoalheap[MAX_ACTIVATESTACK];	//ゴールヒープをアクティブ化

	bot_waypoint_t* checkpoints;					//チェックポイント
	bot_waypoint_t* patrolpoints;					//パトロールポイント
	bot_waypoint_t* curpatrolpoint;					//ボットが目指す現在のパトロールポイント
	int patrolflags;								//パトロールフラグ

} bot_state_t;

//ボットの状態全体をリセットします
void BotResetState(bot_state_t* bs);
//ゲーム内のボットの数を返します
int NumBots(void);
//エンティティに関する情報を返します
void BotEntityInfo(int entnum, aas_entityinfo_t* info);

extern float floattime;
#define FloatTime() floattime

// ゲームソースから
void	QDECL BotAI_Print(int type, char* fmt, ...);
void	QDECL QDECL BotAI_BotInitialChat(bot_state_t* bs, char* type, ...);
void	BotAI_Trace(bsp_trace_t* bsptrace, vec3_t start, vec3_t mins, vec3_t maxs, vec3_t end, int passent, int contentmask);
int		BotAI_GetClientState(int clientNum, playerState_t* state);
int		BotAI_GetEntityState(int entityNum, entityState_t* state);
int		BotAI_GetSnapshotEntity(int clientNum, int sequence, entityState_t* state);
int		BotTeamLeader(bot_state_t* bs);


