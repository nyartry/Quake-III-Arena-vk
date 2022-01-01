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

#include "g_local.h"

level_locals_t	level;

typedef struct
{
	vmCvar_t* vmCvar;
	char* cvarName;
	char* defaultString;
	int			cvarFlags;
	int			modificationCount;  // for tracking changes
	qboolean	trackChange;	    // track this variable, and announce if changed
	qboolean teamShader;        // track and if changed, update shader state
} cvarTable_t;

gentity_t		g_entities[MAX_GENTITIES];
gclient_t		g_clients[MAX_CLIENTS];

vmCvar_t	g_gametype;
vmCvar_t	g_dmflags;
vmCvar_t	g_fraglimit;
vmCvar_t	g_timelimit;
vmCvar_t	g_capturelimit;
vmCvar_t	g_friendlyFire;
vmCvar_t	g_password;
vmCvar_t	g_needpass;
vmCvar_t	g_maxclients;
vmCvar_t	g_maxGameClients;
vmCvar_t	g_dedicated;
vmCvar_t	g_speed;
vmCvar_t	g_gravity;
vmCvar_t	g_cheats;
vmCvar_t	g_knockback;
vmCvar_t	g_quadfactor;
vmCvar_t	g_forcerespawn;
vmCvar_t	g_inactivity;
vmCvar_t	g_debugMove;
vmCvar_t	g_debugDamage;
vmCvar_t	g_debugAlloc;
vmCvar_t	g_weaponRespawn;
vmCvar_t	g_weaponTeamRespawn;
vmCvar_t	g_motd;
vmCvar_t	g_synchronousClients;
vmCvar_t	g_warmup;
vmCvar_t	g_doWarmup;
vmCvar_t	g_restarted;
vmCvar_t	g_log;
vmCvar_t	g_logSync;
vmCvar_t	g_blood;
vmCvar_t	g_podiumDist;
vmCvar_t	g_podiumDrop;
vmCvar_t	g_allowVote;
vmCvar_t	g_teamAutoJoin;
vmCvar_t	g_teamForceBalance;
vmCvar_t	g_banIPs;
vmCvar_t	g_filterBan;
vmCvar_t	g_smoothClients;
vmCvar_t	pmove_fixed;
vmCvar_t	pmove_msec;
vmCvar_t	g_rankings;
vmCvar_t	g_listEntity;

#ifdef MISSIONPACK
vmCvar_t	g_obeliskHealth;
vmCvar_t	g_obeliskRegenPeriod;
vmCvar_t	g_obeliskRegenAmount;
vmCvar_t	g_obeliskRespawnDelay;
vmCvar_t	g_cubeTimeout;
vmCvar_t	g_redteam;
vmCvar_t	g_blueteam;
vmCvar_t	g_singlePlayer;
vmCvar_t	g_enableDust;
vmCvar_t	g_enableBreath;
vmCvar_t	g_proxMineTimeout;
#endif

// bk001129 - made static to avoid aliasing
static cvarTable_t		gameCvarTable[] = {
	// don't override the cheat state set by the system
	{ &g_cheats, "sv_cheats", "", 0, 0, qfalse },

	// noset vars
	{ NULL, "gamename", GAMEVERSION , CVAR_SERVERINFO | CVAR_ROM, 0, qfalse  },
	{ NULL, "gamedate", __DATE__ , CVAR_ROM, 0, qfalse  },
	{ &g_restarted, "g_restarted", "0", CVAR_ROM, 0, qfalse  },
	{ NULL, "sv_mapname", "", CVAR_SERVERINFO | CVAR_ROM, 0, qfalse  },

	// latched vars
	{ &g_gametype, "g_gametype", "0", CVAR_SERVERINFO | CVAR_USERINFO | CVAR_LATCH, 0, qfalse  },

	{ &g_maxclients, "sv_maxclients", "8", CVAR_SERVERINFO | CVAR_LATCH | CVAR_ARCHIVE, 0, qfalse  },
	{ &g_maxGameClients, "g_maxGameClients", "0", CVAR_SERVERINFO | CVAR_LATCH | CVAR_ARCHIVE, 0, qfalse  },

	// change anytime vars
	{ &g_dmflags, "dmflags", "0", CVAR_SERVERINFO | CVAR_ARCHIVE, 0, qtrue  },
	{ &g_fraglimit, "fraglimit", "20", CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, 0, qtrue },
	{ &g_timelimit, "timelimit", "0", CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, 0, qtrue },
	{ &g_capturelimit, "capturelimit", "8", CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_NORESTART, 0, qtrue },

	{ &g_synchronousClients, "g_synchronousClients", "0", CVAR_SYSTEMINFO, 0, qfalse  },

	{ &g_friendlyFire, "g_friendlyFire", "0", CVAR_ARCHIVE, 0, qtrue  },

	{ &g_teamAutoJoin, "g_teamAutoJoin", "0", CVAR_ARCHIVE  },
	{ &g_teamForceBalance, "g_teamForceBalance", "0", CVAR_ARCHIVE  },

	{ &g_warmup, "g_warmup", "20", CVAR_ARCHIVE, 0, qtrue  },
	{ &g_doWarmup, "g_doWarmup", "0", 0, 0, qtrue  },
	{ &g_log, "g_log", "games.log", CVAR_ARCHIVE, 0, qfalse  },
	{ &g_logSync, "g_logSync", "0", CVAR_ARCHIVE, 0, qfalse  },

	{ &g_password, "g_password", "", CVAR_USERINFO, 0, qfalse  },

	{ &g_banIPs, "g_banIPs", "", CVAR_ARCHIVE, 0, qfalse  },
	{ &g_filterBan, "g_filterBan", "1", CVAR_ARCHIVE, 0, qfalse  },

	{ &g_needpass, "g_needpass", "0", CVAR_SERVERINFO | CVAR_ROM, 0, qfalse },

	{ &g_dedicated, "dedicated", "0", 0, 0, qfalse  },

	{ &g_speed, "g_speed", "320", 0, 0, qtrue  },
	{ &g_gravity, "g_gravity", "800", 0, 0, qtrue  },
	{ &g_knockback, "g_knockback", "1000", 0, 0, qtrue  },
	{ &g_quadfactor, "g_quadfactor", "3", 0, 0, qtrue  },
	{ &g_weaponRespawn, "g_weaponrespawn", "5", 0, 0, qtrue  },
	{ &g_weaponTeamRespawn, "g_weaponTeamRespawn", "30", 0, 0, qtrue },
	{ &g_forcerespawn, "g_forcerespawn", "20", 0, 0, qtrue },
	{ &g_inactivity, "g_inactivity", "0", 0, 0, qtrue },
	{ &g_debugMove, "g_debugMove", "0", 0, 0, qfalse },
	{ &g_debugDamage, "g_debugDamage", "0", 0, 0, qfalse },
	{ &g_debugAlloc, "g_debugAlloc", "0", 0, 0, qfalse },
	{ &g_motd, "g_motd", "", 0, 0, qfalse },
	{ &g_blood, "com_blood", "1", 0, 0, qfalse },

	{ &g_podiumDist, "g_podiumDist", "80", 0, 0, qfalse },
	{ &g_podiumDrop, "g_podiumDrop", "70", 0, 0, qfalse },

	{ &g_allowVote, "g_allowVote", "1", CVAR_ARCHIVE, 0, qfalse },
	{ &g_listEntity, "g_listEntity", "0", 0, 0, qfalse },

#ifdef MISSIONPACK
	{ &g_obeliskHealth, "g_obeliskHealth", "2500", 0, 0, qfalse },
	{ &g_obeliskRegenPeriod, "g_obeliskRegenPeriod", "1", 0, 0, qfalse },
	{ &g_obeliskRegenAmount, "g_obeliskRegenAmount", "15", 0, 0, qfalse },
	{ &g_obeliskRespawnDelay, "g_obeliskRespawnDelay", "10", CVAR_SERVERINFO, 0, qfalse },

	{ &g_cubeTimeout, "g_cubeTimeout", "30", 0, 0, qfalse },
	{ &g_redteam, "g_redteam", "Stroggs", CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_USERINFO , 0, qtrue, qtrue },
	{ &g_blueteam, "g_blueteam", "Pagans", CVAR_ARCHIVE | CVAR_SERVERINFO | CVAR_USERINFO , 0, qtrue, qtrue  },
	{ &g_singlePlayer, "ui_singlePlayerActive", "", 0, 0, qfalse, qfalse  },

	{ &g_enableDust, "g_enableDust", "0", CVAR_SERVERINFO, 0, qtrue, qfalse },
	{ &g_enableBreath, "g_enableBreath", "0", CVAR_SERVERINFO, 0, qtrue, qfalse },
	{ &g_proxMineTimeout, "g_proxMineTimeout", "20000", 0, 0, qfalse },
#endif
	{ &g_smoothClients, "g_smoothClients", "1", 0, 0, qfalse},
	{ &pmove_fixed, "pmove_fixed", "0", CVAR_SYSTEMINFO, 0, qfalse},
	{ &pmove_msec, "pmove_msec", "8", CVAR_SYSTEMINFO, 0, qfalse},

	{ &g_rankings, "g_rankings", "0", 0, 0, qfalse}

};

// bk001129 - made static to avoid aliasing
static int gameCvarTableSize = sizeof(gameCvarTable) / sizeof(gameCvarTable[0]);


void G_InitGame(int levelTime, int randomSeed, int restart);
void G_RunFrame(int levelTime);
void G_ShutdownGame(int restart);
void CheckExitRules(void);


/*
================
vmMain

これは、制御がモジュールに渡される唯一の方法です。
これは、.q3vmファイルにコンパイルされた最初の関数である必要があります
================
*/
int vmMain(int command, int arg0, int arg1, int arg2, int arg3, int arg4, int arg5, int arg6, int arg7, int arg8, int arg9, int arg10, int arg11)
{
	switch (command)
	{
		case GAME_INIT:
			G_InitGame(arg0, arg1, arg2);
			return 0;
		case GAME_SHUTDOWN:
			G_ShutdownGame(arg0);
			return 0;
		case GAME_CLIENT_CONNECT:
			return (int)ClientConnect(arg0, arg1, arg2);
		case GAME_CLIENT_THINK:
			ClientThink(arg0);
			return 0;
		case GAME_CLIENT_USERINFO_CHANGED:
			ClientUserinfoChanged(arg0);
			return 0;
		case GAME_CLIENT_DISCONNECT:
			ClientDisconnect(arg0);
			return 0;
		case GAME_CLIENT_BEGIN:
			ClientBegin(arg0);
			return 0;
		case GAME_CLIENT_COMMAND:
			ClientCommand(arg0);
			return 0;
		case GAME_RUN_FRAME:
			G_RunFrame(arg0);
			return 0;
		case GAME_CONSOLE_COMMAND:
			return ConsoleCommand();
		case BOTAI_START_FRAME:
			return BotAIStartFrame(arg0);
	}

	return -1;
}

void QDECL G_Printf(const char* fmt, ...)
{
	va_list		argptr;
	char		text[1024];

	va_start(argptr, fmt);
	vsprintf(text, fmt, argptr);
	va_end(argptr);

	trap_Printf(text);
}

void QDECL G_Error(const char* fmt, ...)
{
	va_list		argptr;
	char		text[1024];

	va_start(argptr, fmt);
	vsprintf(text, fmt, argptr);
	va_end(argptr);

	trap_Error(text);
}

/*
================
G_FindTeams

一致するチームフィールドを持つすべてのエンティティをチェーンします。
エンティティチームは、アイテムグループとマルチエンティティムーバーグループに使用されます。

最初のものを除くすべてで、FL_TEAMSLAVEフラグが設定され、teammasterフィールドが設定されます
最後を除くすべてのチームチェーンフィールドが次のフィールドに設定されます
================
*/
void G_FindTeams(void)
{
	gentity_t* e;
	gentity_t* e2;
	int i;
	int j;

	int c = 0;
	int c2 = 0;

	for (i = 1, e = g_entities + i; i < level.num_entities; i++, e++)
	{
		if ((!e->inuse) 
			|| (!e->team) 
			|| (e->flags & FL_TEAMSLAVE))
		{
			continue;
		}

		e->teammaster = e;
		c++;
		c2++;
		for (j = i + 1, e2 = e + 1; j < level.num_entities; j++, e2++)
		{
			if ((!e2->inuse)
				|| (!e2->team)
				|| (e2->flags & FL_TEAMSLAVE))
			{
				continue;
			}

			if (!strcmp(e->team, e2->team))
			{
				c2++;
				e2->teamchain = e->teamchain;
				e->teamchain = e2;
				e2->teammaster = e;
				e2->flags |= FL_TEAMSLAVE;

				// ターゲットがマスターのみを指すようにしてください
				if (e2->targetname)
				{
					e->targetname = e2->targetname;
					e2->targetname = NULL;
				}
			}
		}
	}

	G_Printf("%i teams with %i entities\n", c, c2);
}

void G_RemapTeamShaders()
{
	#ifdef MISSIONPACK
	char string[1024];
	float f = level.time * 0.001;
	Com_sprintf(string, sizeof(string), "team_icon/%s_red", g_redteam.string);
	AddRemap("textures/ctf2/redteam01", string, f);
	AddRemap("textures/ctf2/redteam02", string, f);
	Com_sprintf(string, sizeof(string), "team_icon/%s_blue", g_blueteam.string);
	AddRemap("textures/ctf2/blueteam01", string, f);
	AddRemap("textures/ctf2/blueteam02", string, f);
	trap_SetConfigstring(CS_SHADERSTATE, BuildShaderStateConfig());
	#endif
}


void G_RegisterCvars(void)
{
	int			i;
	cvarTable_t* cv;
	qboolean remapped = qfalse;

	for (i = 0, cv = gameCvarTable; i < gameCvarTableSize; i++, cv++)
	{
		trap_Cvar_Register(cv->vmCvar, cv->cvarName,
						   cv->defaultString, cv->cvarFlags);
		if (cv->vmCvar)
			cv->modificationCount = cv->vmCvar->modificationCount;

		if (cv->teamShader)
		{
			remapped = qtrue;
		}
	}

	if (remapped)
	{
		G_RemapTeamShaders();
	}

	// check some things
	if (g_gametype.integer < 0 || g_gametype.integer >= GT_MAX_GAME_TYPE)
	{
		G_Printf("g_gametype %i is out of range, defaulting to 0\n", g_gametype.integer);
		trap_Cvar_Set("g_gametype", "0");
	}

	level.warmupModificationCount = g_warmup.modificationCount;
}

void G_UpdateCvars(void)
{
	int			i;
	cvarTable_t* cv;
	qboolean remapped = qfalse;

	for (i = 0, cv = gameCvarTable; i < gameCvarTableSize; i++, cv++)
	{
		if (cv->vmCvar)
		{
			trap_Cvar_Update(cv->vmCvar);

			if (cv->modificationCount != cv->vmCvar->modificationCount)
			{
				cv->modificationCount = cv->vmCvar->modificationCount;

				if (cv->trackChange)
				{
					trap_SendServerCommand(-1, va("print \"Server: %s changed to %s\n\"",
										   cv->cvarName, cv->vmCvar->string));
				}

				if (cv->teamShader)
				{
					remapped = qtrue;
				}
			}
		}
	}

	if (remapped)
	{
		G_RemapTeamShaders();
	}
}

void G_InitGame(int levelTime, int randomSeed, int restart)
{
	int					i;

	G_Printf("------- Game Initialization -------\n");
	G_Printf("gamename: %s\n", GAMEVERSION);
	G_Printf("gamedate: %s\n", __DATE__);

	srand(randomSeed);

	G_RegisterCvars();

	G_ProcessIPBans();

	G_InitMemory();

	// set some level globals
	memset(&level, 0, sizeof(level));
	level.time = levelTime;
	level.startTime = levelTime;

	level.snd_fry = G_SoundIndex("sound/player/fry.wav");	// FIXME standing in lava / slime

	if (g_gametype.integer != GT_SINGLE_PLAYER && g_log.string[0])
	{
		if (g_logSync.integer)
		{
			trap_FS_FOpenFile(g_log.string, &level.logFile, FS_APPEND_SYNC);
		}
		else
		{
			trap_FS_FOpenFile(g_log.string, &level.logFile, FS_APPEND);
		}
		if (!level.logFile)
		{
			G_Printf("WARNING: Couldn't open logfile: %s\n", g_log.string);
		}
		else
		{
			char	serverinfo[MAX_INFO_STRING];

			trap_GetServerinfo(serverinfo, sizeof(serverinfo));

			G_LogPrintf("------------------------------------------------------------\n");
			G_LogPrintf("InitGame: %s\n", serverinfo);
		}
	}
	else
	{
		G_Printf("Not logging to disk.\n");
	}

	G_InitWorldSession();

	// initialize all entities for this game
	memset(g_entities, 0, MAX_GENTITIES * sizeof(g_entities[0]));
	level.gentities = g_entities;

	// initialize all clients for this game
	level.maxclients = g_maxclients.integer;
	memset(g_clients, 0, MAX_CLIENTS * sizeof(g_clients[0]));
	level.clients = g_clients;

	// set client fields on player ents
	for (i = 0; i < level.maxclients; i++)
	{
		g_entities[i].client = level.clients + i;
	}

	// always leave room for the max number of clients,
	// even if they aren't all used, so numbers inside that
	// range are NEVER anything but clients
	level.num_entities = MAX_CLIENTS;

	// let the server system know where the entites are
	trap_LocateGameData(level.gentities, level.num_entities, sizeof(gentity_t),
						&level.clients[0].ps, sizeof(level.clients[0]));

	// reserve some spots for dead player bodies
	InitBodyQue();

	ClearRegisteredItems();

	// parse the key/value pairs and spawn gentities
	G_SpawnEntitiesFromString();

	// general initialization
	G_FindTeams();

	// make sure we have flags for CTF, etc
	if (g_gametype.integer >= GT_TEAM)
	{
		G_CheckTeamItems();
	}

	SaveRegisteredItems();

	G_Printf("-----------------------------------\n");

	if (g_gametype.integer == GT_SINGLE_PLAYER || trap_Cvar_VariableIntegerValue("com_buildScript"))
	{
		G_ModelIndex(SP_PODIUM_MODEL);
		G_SoundIndex("sound/player/gurp1.wav");
		G_SoundIndex("sound/player/gurp2.wav");
	}

	if (trap_Cvar_VariableIntegerValue("bot_enable"))
	{
		BotAISetup(restart);
		BotAILoadMap(restart);
		G_InitBots(restart);
	}

	G_RemapTeamShaders();

}


void G_ShutdownGame(int restart)
{
	G_Printf("==== ShutdownGame ====\n");

	if (level.logFile)
	{
		G_LogPrintf("ShutdownGame:\n");
		G_LogPrintf("------------------------------------------------------------\n");
		trap_FS_FCloseFile(level.logFile);
	}

	// write all the client session data so we can get it back
	G_WriteSessionData();

	if (trap_Cvar_VariableIntegerValue("bot_enable"))
	{
		BotAIShutdown(restart);
	}
}



//===================================================================

#ifndef GAME_HARD_LINKED
//これはここだけなので、q_shared.cとbg_*.cの関数はリンクできます
void QDECL Com_Error(int level, const char* error, ...)
{
	va_list		argptr;
	char		text[1024];

	va_start(argptr, error);
	vsprintf(text, error, argptr);
	va_end(argptr);

	G_Error("%s", text);
}

void QDECL Com_Printf(const char* msg, ...)
{
	va_list		argptr;
	char		text[1024];

	va_start(argptr, msg);
	vsprintf(text, msg, argptr);
	va_end(argptr);

	G_Printf("%s", text);
}

#endif

/*
========================================================================

PLAYER COUNTING / SCORE SORTING

========================================================================
*/

/*
=============
AddTournamentPlayer

トーナメントプレーヤーが2人未満の場合は、観客をゲームに入れて再起動します
=============
*/
void AddTournamentPlayer(void)
{
	int			i;
	gclient_t* client;
	gclient_t* nextInLine;

	if (level.numPlayingClients >= 2)
	{
		return;
	}

	// never change during intermission
	if (level.intermissiontime)
	{
		return;
	}

	nextInLine = NULL;

	for (i = 0; i < level.maxclients; i++)
	{
		client = &level.clients[i];
		if (client->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		if (client->sess.sessionTeam != TEAM_SPECTATOR)
		{
			continue;
		}
		// never select the dedicated follow or scoreboard clients
		if (client->sess.spectatorState == SPECTATOR_SCOREBOARD ||
			client->sess.spectatorClient < 0)
		{
			continue;
		}

		if (!nextInLine || client->sess.spectatorTime < nextInLine->sess.spectatorTime)
		{
			nextInLine = client;
		}
	}

	if (!nextInLine)
	{
		return;
	}

	level.warmupTime = -1;

	// set them to free-for-all team
	SetTeam(&g_entities[nextInLine - level.clients], "f");
}

/*
=======================
RemoveTournamentLoser

敗者をラインの後ろの観客にする
=======================
*/
void RemoveTournamentLoser(void)
{
	int			clientNum;

	if (level.numPlayingClients != 2)
	{
		return;
	}

	clientNum = level.sortedClients[1];

	if (level.clients[clientNum].pers.connected != CON_CONNECTED)
	{
		return;
	}

	// make them a spectator
	SetTeam(&g_entities[clientNum], "s");
}

void RemoveTournamentWinner(void)
{
	int			clientNum;

	if (level.numPlayingClients != 2)
	{
		return;
	}

	clientNum = level.sortedClients[0];

	if (level.clients[clientNum].pers.connected != CON_CONNECTED)
	{
		return;
	}

	// make them a spectator
	SetTeam(&g_entities[clientNum], "s");
}

void AdjustTournamentScores(void)
{
	int			clientNum;

	clientNum = level.sortedClients[0];
	if (level.clients[clientNum].pers.connected == CON_CONNECTED)
	{
		level.clients[clientNum].sess.wins++;
		ClientUserinfoChanged(clientNum);
	}

	clientNum = level.sortedClients[1];
	if (level.clients[clientNum].pers.connected == CON_CONNECTED)
	{
		level.clients[clientNum].sess.losses++;
		ClientUserinfoChanged(clientNum);
	}

}

int QDECL SortRanks(const void* a, const void* b)
{
	gclient_t* ca, * cb;

	ca = &level.clients[*(int*)a];
	cb = &level.clients[*(int*)b];

	// sort special clients last
	if (ca->sess.spectatorState == SPECTATOR_SCOREBOARD || ca->sess.spectatorClient < 0)
	{
		return 1;
	}
	if (cb->sess.spectatorState == SPECTATOR_SCOREBOARD || cb->sess.spectatorClient < 0)
	{
		return -1;
	}

	// then connecting clients
	if (ca->pers.connected == CON_CONNECTING)
	{
		return 1;
	}
	if (cb->pers.connected == CON_CONNECTING)
	{
		return -1;
	}


	// then spectators
	if (ca->sess.sessionTeam == TEAM_SPECTATOR && cb->sess.sessionTeam == TEAM_SPECTATOR)
	{
		if (ca->sess.spectatorTime < cb->sess.spectatorTime)
		{
			return -1;
		}
		if (ca->sess.spectatorTime > cb->sess.spectatorTime)
		{
			return 1;
		}
		return 0;
	}
	if (ca->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return 1;
	}
	if (cb->sess.sessionTeam == TEAM_SPECTATOR)
	{
		return -1;
	}

	// then sort by score
	if (ca->ps.persistant[PERS_SCORE]
	> cb->ps.persistant[PERS_SCORE])
	{
		return -1;
	}
	if (ca->ps.persistant[PERS_SCORE]
		< cb->ps.persistant[PERS_SCORE])
	{
		return 1;
	}
	return 0;
}

/*
============
CalculateRanks

すべてのプレーヤーのスコアランクを再計算します。
これは、クライアントの接続、開始、切断、終了、およびチーム変更のたびに呼び出されます。
============
*/
void CalculateRanks(void)
{
	int		i;
	int		rank;
	int		score;
	int		newScore;
	gclient_t* cl;

	level.follow1 = -1;
	level.follow2 = -1;
	level.numConnectedClients = 0;
	level.numNonSpectatorClients = 0;
	level.numPlayingClients = 0;
	level.numVotingClients = 0;		// don't count bots
	for (i = 0; i < TEAM_NUM_TEAMS; i++)
	{
		level.numteamVotingClients[i] = 0;
	}
	for (i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected != CON_DISCONNECTED)
		{
			level.sortedClients[level.numConnectedClients] = i;
			level.numConnectedClients++;

			if (level.clients[i].sess.sessionTeam != TEAM_SPECTATOR)
			{
				level.numNonSpectatorClients++;

				// decide if this should be auto-followed
				if (level.clients[i].pers.connected == CON_CONNECTED)
				{
					level.numPlayingClients++;
					if (!(g_entities[i].r.svFlags & SVF_BOT))
					{
						level.numVotingClients++;
						if (level.clients[i].sess.sessionTeam == TEAM_RED)
							level.numteamVotingClients[0]++;
						else if (level.clients[i].sess.sessionTeam == TEAM_BLUE)
							level.numteamVotingClients[1]++;
					}
					if (level.follow1 == -1)
					{
						level.follow1 = i;
					}
					else if (level.follow2 == -1)
					{
						level.follow2 = i;
					}
				}
			}
		}
	}

	qsort(level.sortedClients, level.numConnectedClients,
		  sizeof(level.sortedClients[0]), SortRanks);

	// set the rank value for all clients that are connected and not spectators
	if (g_gametype.integer >= GT_TEAM)
	{
		// in team games, rank is just the order of the teams, 0=red, 1=blue, 2=tied
		for (i = 0; i < level.numConnectedClients; i++)
		{
			cl = &level.clients[level.sortedClients[i]];
			if (level.teamScores[TEAM_RED] == level.teamScores[TEAM_BLUE])
			{
				cl->ps.persistant[PERS_RANK] = 2;
			}
			else if (level.teamScores[TEAM_RED] > level.teamScores[TEAM_BLUE])
			{
				cl->ps.persistant[PERS_RANK] = 0;
			}
			else
			{
				cl->ps.persistant[PERS_RANK] = 1;
			}
		}
	}
	else
	{
		rank = -1;
		score = 0;
		for (i = 0; i < level.numPlayingClients; i++)
		{
			cl = &level.clients[level.sortedClients[i]];
			newScore = cl->ps.persistant[PERS_SCORE];
			if (i == 0 || newScore != score)
			{
				rank = i;
				// assume we aren't tied until the next client is checked
				level.clients[level.sortedClients[i]].ps.persistant[PERS_RANK] = rank;
			}
			else
			{
				// we are tied with the previous client
				level.clients[level.sortedClients[i - 1]].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
				level.clients[level.sortedClients[i]].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
			}
			score = newScore;
			if (g_gametype.integer == GT_SINGLE_PLAYER && level.numPlayingClients == 1)
			{
				level.clients[level.sortedClients[i]].ps.persistant[PERS_RANK] = rank | RANK_TIED_FLAG;
			}
		}
	}

	// set the CS_SCORES1/2 configstrings, which will be visible to everyone
	if (g_gametype.integer >= GT_TEAM)
	{
		trap_SetConfigstring(CS_SCORES1, va("%i", level.teamScores[TEAM_RED]));
		trap_SetConfigstring(CS_SCORES2, va("%i", level.teamScores[TEAM_BLUE]));
	}
	else
	{
		if (level.numConnectedClients == 0)
		{
			trap_SetConfigstring(CS_SCORES1, va("%i", SCORE_NOT_PRESENT));
			trap_SetConfigstring(CS_SCORES2, va("%i", SCORE_NOT_PRESENT));
		}
		else if (level.numConnectedClients == 1)
		{
			trap_SetConfigstring(CS_SCORES1, va("%i", level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE]));
			trap_SetConfigstring(CS_SCORES2, va("%i", SCORE_NOT_PRESENT));
		}
		else
		{
			trap_SetConfigstring(CS_SCORES1, va("%i", level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE]));
			trap_SetConfigstring(CS_SCORES2, va("%i", level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE]));
		}
	}

	// see if it is time to end the level
	CheckExitRules();

	// if we are at the intermission, send the new info to everyone
	if (level.intermissiontime)
	{
		SendScoreboardMessageToAllClients();
	}
}


/*
========================================================================

MAP CHANGING

========================================================================
*/

/*
========================
SendScoreboardMessageToAllClients

BeginIntermission時、およびチームの出入り/強制変更によりランクが再計算されるたびにこれを実行します
========================
*/
void SendScoreboardMessageToAllClients(void)
{
	int		i;

	for (i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].pers.connected == CON_CONNECTED)
		{
			DeathmatchScoreboardMessage(g_entities + i);
		}
	}
}

/*
========================
MoveClientToIntermission

休憩が始まると、これはすべてのプレイヤーに呼び出されます。
新しいクライアントが接続すると、これはspawn関数の後に呼び出されます。
========================
*/
void MoveClientToIntermission(gentity_t* ent)
{
	// take out of follow mode if needed
	if (ent->client->sess.spectatorState == SPECTATOR_FOLLOW)
	{
		StopFollowing(ent);
	}

	// move to the spot
	VectorCopy(level.intermission_origin, ent->s.origin);
	VectorCopy(level.intermission_origin, ent->client->ps.origin);
	VectorCopy(level.intermission_angle, ent->client->ps.viewangles);
	ent->client->ps.pm_type = PM_INTERMISSION;

	// clean up powerup info
	memset(ent->client->ps.powerups, 0, sizeof(ent->client->ps.powerups));

	ent->client->ps.eFlags = 0;
	ent->s.eFlags = 0;
	ent->s.eType = ET_GENERAL;
	ent->s.modelindex = 0;
	ent->s.loopSound = 0;
	ent->s.event = 0;
	ent->r.contents = 0;
}

/*
==================
FindIntermissionPoint

これは、観客のスポーンにも使用されます
==================
*/
void FindIntermissionPoint(void)
{
	// 休憩スポットを探す（要するに、復活ポイント？）
	gentity_t* ent = G_Find(NULL, FOFS(classname), "info_player_intermission");
	if (!ent)
	{	
		// マップ作成者が休憩ポイントを置くのを忘れました...
		SelectSpawnPoint(vec3_origin, level.intermission_origin, level.intermission_angle);
	}
	else
	{
		VectorCopy(ent->s.origin, level.intermission_origin);
		VectorCopy(ent->s.angles, level.intermission_angle);
		// ターゲットがある場合は、それに目を向けてください
		if (ent->target)
		{
			gentity_t* target = G_PickTarget(ent->target);
			if (target)
			{
				vec3_t dir;
				VectorSubtract(target->s.origin, level.intermission_origin, dir);
				vectoangles(dir, level.intermission_angle);
			}
		}
	}

}

void BeginIntermission(void)
{
	gentity_t* client;

	if (level.intermissiontime)
	{
		return;// すでにアクティブ
	}

	// トーナメントモードの場合は、勝ち/負けを変更します
	if (g_gametype.integer == GT_TOURNAMENT)
	{
		AdjustTournamentScores();
	}

	level.intermissiontime = level.time;
	FindIntermissionPoint();

	#ifdef MISSIONPACK
	if (g_singlePlayer.integer)
	{
		trap_Cvar_Set("ui_singlePlayerActive", "0");
		UpdateTournamentInfo();
	}
	#else
	//シングルプレイヤーゲームの場合
	if (g_gametype.integer == GT_SINGLE_PLAYER)
	{
		UpdateTournamentInfo();
		SpawnModelsOnVictoryPads();
	}
	#endif

	//すべてのクライアントを休憩ポイントに移動します
	for (int i = 0; i < level.maxclients; i++)
	{
		client = g_entities + i;
		if (!client->inuse)
		{
			continue;
		}
		// 死んだらリスポーン
		if (client->health <= 0)
		{
			respawn(client);
		}
		MoveClientToIntermission(client);
	}

	// 現在のスコアをすべてのクライアントに送信します
	SendScoreboardMessageToAllClients();

}

/*
=============
ExitLevel

休憩が終了すると、サーバーは強制終了されるか、「nextmap」cvarに基づいて新しいレベルに移動されます。
=============
*/
void ExitLevel(void)
{
	gclient_t* cl;

	//ボットの交配
	BotInterbreedEndMatch();

	// トーナメントマップを実行している場合は、敗者を観客のステータスにキックします。
	// これにより、次の観客が自動的に取得され、再起動されます。
	if (g_gametype.integer == GT_TOURNAMENT)
	{
		if (!level.restarted)
		{
			RemoveTournamentLoser();
			trap_SendConsoleCommand(EXEC_APPEND, "map_restart 0\n");
			level.restarted = qtrue;
			level.changemap = NULL;
			level.intermissiontime = 0;
		}
		return;
	}

	trap_SendConsoleCommand(EXEC_APPEND, "vstr nextmap\n");
	level.changemap = NULL;
	level.intermissiontime = 0;

	// 休憩時間に入らないように、すべてのスコアをリセットします
	level.teamScores[TEAM_RED] = 0;
	level.teamScores[TEAM_BLUE] = 0;
	for (int i = 0; i < g_maxclients.integer; i++)
	{
		cl = level.clients + i;
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		cl->ps.persistant[PERS_SCORE] = 0;
	}

	// CON CONNECTINGに変更する前に、ここでこれを行う必要があります
	G_WriteSessionData();

	// すべてのクライアントの状態を接続に変更して、
	// 次のレベルへの初期のプレーヤーは、他のプレーヤーが再接続を完了していないことを認識します
	for (int i = 0; i < g_maxclients.integer; i++)
	{
		if (level.clients[i].pers.connected == CON_CONNECTED)
		{
			level.clients[i].pers.connected = CON_CONNECTING;
		}
	}

}

/*
=================
G_LogPrintf

ログファイルが開いている場合は、タイムスタンプを付けてログファイルに出力します
=================
*/
void QDECL G_LogPrintf(const char* fmt, ...)
{
	va_list argptr;
	char string[1024];

	int sec = level.time / 1000;

	int min = sec / 60;
	sec -= min * 60;
	int tens = sec / 10;
	sec -= tens * 10;

	Com_sprintf(string, sizeof(string), "%3i:%i%i ", min, tens, sec);

	va_start(argptr, fmt);
	vsprintf(string + 7, fmt, argptr);
	va_end(argptr);

	if (g_dedicated.integer)
	{
		G_Printf("%s", string + 7);
	}

	if (!level.logFile)
	{
		return;
	}

	trap_FS_Write(string, (int)strlen(string), level.logFile);
}

/*
================
LogExit

このゲームに関する情報をログファイルに追加します
================
*/
void LogExit(const char* string)
{
	gclient_t* cl;

	#ifdef MISSIONPACK // bk001205
	qboolean won = qtrue;
	#endif

	G_LogPrintf("Exit: %s\n", string);

	level.intermissionQueued = level.time;

	// これにより、クライアントは音声を再生できなくなります
	// キューに入れられた休憩が始まると、それは切断されます
	trap_SetConfigstring(CS_INTERMISSION, "1");

	// 32を超えるスコアを送信しないでください (FIXME?)
	int numSorted = level.numConnectedClients;
	if (numSorted > 32)
	{
		numSorted = 32;
	}

	if (g_gametype.integer >= GT_TEAM)
	{
		G_LogPrintf("red:%i  blue:%i\n",
					level.teamScores[TEAM_RED], level.teamScores[TEAM_BLUE]);
	}

	for (int i = 0; i < numSorted; i++)
	{
		cl = &level.clients[level.sortedClients[i]];

		if (cl->sess.sessionTeam == TEAM_SPECTATOR)
		{
			continue;
		}
		if (cl->pers.connected == CON_CONNECTING)
		{
			continue;
		}

		int ping = cl->ps.ping < 999 ? cl->ps.ping : 999;

		G_LogPrintf("score: %i  ping: %i  client: %i %s\n", cl->ps.persistant[PERS_SCORE], ping, level.sortedClients[i], cl->pers.netname);
		#ifdef MISSIONPACK
		if (g_singlePlayer.integer && g_gametype.integer == GT_TOURNAMENT)
		{
			if (g_entities[cl - level.clients].r.svFlags & SVF_BOT && cl->ps.persistant[PERS_RANK] == 0)
			{
				won = qfalse;
			}
		}
		#endif

	}

	#ifdef MISSIONPACK
	if (g_singlePlayer.integer)
	{
		if (g_gametype.integer >= GT_CTF)
		{
			won = level.teamScores[TEAM_RED] > level.teamScores[TEAM_BLUE];
		}
		trap_SendConsoleCommand(EXEC_APPEND, (won) ? "spWin\n" : "spLose\n");
	}
	#endif


}


/*
=================
CheckIntermissionExit

レベルは最低5秒間休憩時間に留まります。すべてのプレイヤーが続行したい場合、レベルは終了します。
1人以上のプレーヤーが続行を承認していない場合、ゲームは10秒待ってから続行します。
=================
*/
void CheckIntermissionExit(void)
{
	if (g_gametype.integer == GT_SINGLE_PLAYER)
	{
		return;
	}

	int ready = 0;
	int notReady = 0;
	gclient_t* cl;
	int readyMask = 0;

	// 準備ができているプレーヤーを確認する
	for (int i = 0; i < g_maxclients.integer; i++)
	{
		cl = level.clients + i;
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		if (g_entities[cl->ps.clientNum].r.svFlags & SVF_BOT)
		{
			continue;
		}

		if (cl->readyToExit)
		{
			ready++;
			if (i < 16)
			{
				readyMask |= 1 << i;
			}
		}
		else
		{
			notReady++;
		}
	}

	//スコアボードに表示できるように、readyMaskを各プレーヤーの統計にコピーします
	for (int i = 0; i < g_maxclients.integer; i++)
	{
		cl = level.clients + i;
		if (cl->pers.connected != CON_CONNECTED)
		{
			continue;
		}
		cl->ps.stats[STAT_CLIENTS_READY] = readyMask;
	}

	//5秒以内に終了しないでください
	if (level.time < level.intermissiontime + 5000)
	{
		return;
	}

	// 誰も行きたくない場合は、タイマーをクリアします
	if (!ready)
	{
		level.readyToExit = qfalse;
		return;
	}

	// みんな行きたいなら今行く
	if (!notReady)
	{
		ExitLevel();
		return;
	}

	// 準備ができた最初の人が10秒のタイムアウトを開始します
	if (!level.readyToExit)
	{
		level.readyToExit = qtrue;
		level.exitTime = level.time;
	}

	// 少なくとも1人のプレイヤーが退場を希望してから10秒待った場合は、先に進んでください
	if (level.time < level.exitTime + 10000)
	{
		return;
	}

	ExitLevel();
}

qboolean ScoreIsTied(void)
{
	if (level.numPlayingClients < 2)
	{
		return qfalse;
	}

	if (g_gametype.integer >= GT_TEAM)
	{
		return level.teamScores[TEAM_RED] == level.teamScores[TEAM_BLUE];
	}

	int a = level.clients[level.sortedClients[0]].ps.persistant[PERS_SCORE];
	int b = level.clients[level.sortedClients[1]].ps.persistant[PERS_SCORE];

	return a == b;
}

/*
=================
CheckExitRules

出口が適格となる時間と全員が休憩スポットに移動する時間の間に遅延があるため、最後の断片を見ることができます。
=================
*/
void CheckExitRules(void)
{
	int			i;
	gclient_t* cl;
	// if at the intermission, wait for all non-bots to
	// signal ready, then go to next level
	if (level.intermissiontime)
	{
		CheckIntermissionExit();
		return;
	}

	if (level.intermissionQueued)
	{
		#ifdef MISSIONPACK
		int time = (g_singlePlayer.integer) ? SP_INTERMISSION_DELAY_TIME : INTERMISSION_DELAY_TIME;
		if (level.time - level.intermissionQueued >= time)
		{
			level.intermissionQueued = 0;
			BeginIntermission();
		}
		#else
		if (level.time - level.intermissionQueued >= INTERMISSION_DELAY_TIME)
		{
			level.intermissionQueued = 0;
			BeginIntermission();
		}
		#endif
		return;
	}

	// check for sudden death
	if (ScoreIsTied())
	{
		// always wait for sudden death
		return;
	}

	if (g_timelimit.integer && !level.warmupTime)
	{
		if (level.time - level.startTime >= g_timelimit.integer * 60000)
		{
			trap_SendServerCommand(-1, "print \"Timelimit hit.\n\"");
			LogExit("Timelimit hit.");
			return;
		}
	}

	if (level.numPlayingClients < 2)
	{
		return;
	}

	if (g_gametype.integer < GT_CTF && g_fraglimit.integer)
	{
		if (level.teamScores[TEAM_RED] >= g_fraglimit.integer)
		{
			trap_SendServerCommand(-1, "print \"Red hit the fraglimit.\n\"");
			LogExit("Fraglimit hit.");
			return;
		}

		if (level.teamScores[TEAM_BLUE] >= g_fraglimit.integer)
		{
			trap_SendServerCommand(-1, "print \"Blue hit the fraglimit.\n\"");
			LogExit("Fraglimit hit.");
			return;
		}

		for (i = 0; i < g_maxclients.integer; i++)
		{
			cl = level.clients + i;
			if (cl->pers.connected != CON_CONNECTED)
			{
				continue;
			}
			if (cl->sess.sessionTeam != TEAM_FREE)
			{
				continue;
			}

			if (cl->ps.persistant[PERS_SCORE] >= g_fraglimit.integer)
			{
				LogExit("Fraglimit hit.");
				trap_SendServerCommand(-1, va("print \"%s" S_COLOR_WHITE " hit the fraglimit.\n\"",
									   cl->pers.netname));
				return;
			}
		}
	}

	if (g_gametype.integer >= GT_CTF && g_capturelimit.integer)
	{

		if (level.teamScores[TEAM_RED] >= g_capturelimit.integer)
		{
			trap_SendServerCommand(-1, "print \"Red hit the capturelimit.\n\"");
			LogExit("Capturelimit hit.");
			return;
		}

		if (level.teamScores[TEAM_BLUE] >= g_capturelimit.integer)
		{
			trap_SendServerCommand(-1, "print \"Blue hit the capturelimit.\n\"");
			LogExit("Capturelimit hit.");
			return;
		}
	}
}



/*
========================================================================

FUNCTIONS CALLED EVERY FRAME

========================================================================
*/


/*
=============
CheckTournament

フレームになったら、トーナメントプレーヤーの状態の変化を確認します
=============
*/
void CheckTournament(void)
{
	// map_restartのクライアントに対してConnectやClientBeginを呼び出す前に、
	// 3つのゲームフレームを実行するため、確認してください
	if (level.numPlayingClients == 0)
	{
		return;
	}

	if (g_gametype.integer == GT_TOURNAMENT)
	{

		// 必要に応じて観客を引き込む
		if (level.numPlayingClients < 2)
		{
			AddTournamentPlayer();
		}

		// プレーヤーが2人いない場合は、「プレーヤーを待つ」に戻ります。
		if (level.numPlayingClients != 2)
		{
			if (level.warmupTime != -1)
			{
				level.warmupTime = -1;
				trap_SetConfigstring(CS_WARMUP, va("%i", level.warmupTime));
				G_LogPrintf("Warmup:\n");
			}
			return;
		}

		if (level.warmupTime == 0)
		{
			return;
		}

		// コンソールでウォームアップが変更された場合は、再起動します
		if (g_warmup.modificationCount != level.warmupModificationCount)
		{
			level.warmupModificationCount = g_warmup.modificationCount;
			level.warmupTime = -1;
		}

		// すべてのプレイヤーが到着したら、カウントダウンを開始します
		if (level.warmupTime < 0)
		{
			if (level.numPlayingClients == 2)
			{
				//余分な遅延を考慮して-1でファッジ
				level.warmupTime = level.time + (g_warmup.integer - 1) * 1000;
				trap_SetConfigstring(CS_WARMUP, va("%i", level.warmupTime));
			}
			return;
		}

		// ウォームアップ時間がカウントダウンした場合は、再起動します
		if (level.time > level.warmupTime)
		{
			level.warmupTime += 10000;
			trap_Cvar_Set("g_restarted", "1");
			trap_SendConsoleCommand(EXEC_APPEND, "map_restart 0\n");
			level.restarted = qtrue;
			return;
		}
	}
	else if (g_gametype.integer != GT_SINGLE_PLAYER && level.warmupTime != 0)
	{
		int counts[TEAM_NUM_TEAMS];
		qboolean notEnough = qfalse;

		if (g_gametype.integer > GT_TEAM)
		{
			counts[TEAM_BLUE] = TeamCount(-1, TEAM_BLUE);
			counts[TEAM_RED] = TeamCount(-1, TEAM_RED);

			if (counts[TEAM_RED] < 1 || counts[TEAM_BLUE] < 1)
			{
				notEnough = qtrue;
			}
		}
		else if (level.numPlayingClients < 2)
		{
			notEnough = qtrue;
		}

		if (notEnough)
		{
			if (level.warmupTime != -1)
			{
				level.warmupTime = -1;
				trap_SetConfigstring(CS_WARMUP, va("%i", level.warmupTime));
				G_LogPrintf("Warmup:\n");
			}
			return; // まだチームメンバーを待っています
		}

		if (level.warmupTime == 0)
		{
			return;
		}

		//コンソールでウォームアップが変更された場合は、再起動します
		if (g_warmup.modificationCount != level.warmupModificationCount)
		{
			level.warmupModificationCount = g_warmup.modificationCount;
			level.warmupTime = -1;
		}

		//すべてのプレイヤーが到着したら、カウントダウンを開始します
		if (level.warmupTime < 0)
		{
			// 余分な遅延を考慮して-1でファッジ
			level.warmupTime = level.time + (g_warmup.integer - 1) * 1000;
			trap_SetConfigstring(CS_WARMUP, va("%i", level.warmupTime));
			return;
		}

		// ウォームアップ時間がカウントダウンした場合は、再起動します
		if (level.time > level.warmupTime)
		{
			level.warmupTime += 10000;
			trap_Cvar_Set("g_restarted", "1");
			trap_SendConsoleCommand(EXEC_APPEND, "map_restart 0\n");
			level.restarted = qtrue;
			return;
		}
	}
}

void CheckVote(void)
{
	if (level.voteExecuteTime && level.voteExecuteTime < level.time)
	{
		level.voteExecuteTime = 0;
		trap_SendConsoleCommand(EXEC_APPEND, va("%s\n", level.voteString));
	}

	if (!level.voteTime)
	{
		return;
	}

	if (level.time - level.voteTime >= VOTE_TIME)
	{
		trap_SendServerCommand(-1, "print \"Vote failed.\n\"");
	}
	else
	{
		// ATVI Q3 1.32 Patch #9, WNF
		if (level.voteYes > level.numVotingClients / 2)
		{
			// コマンドを実行してから、投票を削除します
			trap_SendServerCommand(-1, "print \"Vote passed.\n\"");
			level.voteExecuteTime = level.time + 3000;
		}
		else if (level.voteNo >= level.numVotingClients / 2)
		{
			// タイムアウトと同じ動作
			trap_SendServerCommand(-1, "print \"Vote failed.\n\"");
		}
		else
		{
			// まだ過半数を待っています
			return;
		}
	}
	level.voteTime = 0;
	trap_SetConfigstring(CS_VOTE_TIME, "");

}

void PrintTeam(int team, char* message)
{
	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].sess.sessionTeam != team)
		{
			continue;
		}
		trap_SendServerCommand(i, message);
	}
}

void SetLeader(int team, int client)
{
	if (level.clients[client].pers.connected == CON_DISCONNECTED)
	{
		PrintTeam(team, va("print \"%s is not connected\n\"", level.clients[client].pers.netname));
		return;
	}

	if (level.clients[client].sess.sessionTeam != team)
	{
		PrintTeam(team, va("print \"%s is not on the team anymore\n\"", level.clients[client].pers.netname));
		return;
	}
	
	for (int i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].sess.sessionTeam != team)
		{
			continue;
		}
		if (level.clients[i].sess.teamLeader)
		{
			level.clients[i].sess.teamLeader = qfalse;
			ClientUserinfoChanged(i);
		}
	}

	level.clients[client].sess.teamLeader = qtrue;
	ClientUserinfoChanged(client);
	PrintTeam(team, va("print \"%s is the new team leader\n\"", level.clients[client].pers.netname));
}

void CheckTeamLeader(int team)
{
	int i;

	for (i = 0; i < level.maxclients; i++)
	{
		if (level.clients[i].sess.sessionTeam != team)//sessはSessionの略
		{
			continue;
		}
		if (level.clients[i].sess.teamLeader)//チームリーダーがすでに設定されていたら、何もせずに関数を抜ける
		{
			break;
		}
	}

	//上記の処理でチームリーターが設定されていなかった事がわかったら、以下の処理でリーダーを探し、設定する
	if (i >= level.maxclients)
	{
		for (i = 0; i < level.maxclients; i++)
		{
			if (level.clients[i].sess.sessionTeam != team)
			{
				continue;
			}
			if (!(g_entities[i].r.svFlags & SVF_BOT))
			{
				level.clients[i].sess.teamLeader = qtrue;
				break;
			}
		}

		for (i = 0; i < level.maxclients; i++)
		{
			if (level.clients[i].sess.sessionTeam != team)
			{
				continue;
			}

			level.clients[i].sess.teamLeader = qtrue;
			break;
		}
	}
}

void CheckTeamVote(int team)
{
	int cs_offset;

	if (team == TEAM_RED)
	{
		cs_offset = 0;
	}
	else if (team == TEAM_BLUE)
	{
		cs_offset = 1;
	}
	else
	{
		return;
	}

	if (!level.teamVoteTime[cs_offset])
	{
		return;
	}
	if (level.time - level.teamVoteTime[cs_offset] >= VOTE_TIME)
	{
		trap_SendServerCommand(-1, "print \"Team vote failed.\n\"");
	}
	else
	{
		if (level.teamVoteYes[cs_offset] > level.numteamVotingClients[cs_offset] / 2)
		{
			// コマンドを実行してから、投票を削除します
			trap_SendServerCommand(-1, "print \"Team vote passed.\n\"");
			//
			if (!Q_strncmp("leader", level.teamVoteString[cs_offset], 6))
			{
				//チームリーダーを設定する
				SetLeader(team, atoi(level.teamVoteString[cs_offset] + 7));
			}
			else
			{
				trap_SendConsoleCommand(EXEC_APPEND, va("%s\n", level.teamVoteString[cs_offset]));
			}
		}
		else if (level.teamVoteNo[cs_offset] >= level.numteamVotingClients[cs_offset] / 2)
		{
			// タイムアウトと同じ動作
			trap_SendServerCommand(-1, "print \"Team vote failed.\n\"");
		}
		else
		{
			// まだ過半数を待っています
			return;
		}
	}
	level.teamVoteTime[cs_offset] = 0;
	trap_SetConfigstring(CS_TEAMVOTE_TIME + cs_offset, "");

}

void CheckCvars(void)
{
	static int lastMod = -1;

	if (g_password.modificationCount != lastMod)
	{
		lastMod = g_password.modificationCount;
		if (*g_password.string && Q_stricmp(g_password.string, "none"))
		{
			trap_Cvar_Set("g_needpass", "1");
		}
		else
		{
			trap_Cvar_Set("g_needpass", "0");
		}
	}
}

/*
=============
G_RunThink

必要に応じて、このフレームの思考コードを実行します
=============
*/
void G_RunThink(gentity_t* ent)
{
	float	thinktime;

	thinktime = ent->nextthink;
	if (thinktime <= 0)
	{
		return;
	}
	if (thinktime > level.time)
	{
		return;
	}

	ent->nextthink = 0;
	if (!ent->think)
	{
		G_Error("NULL ent->think");
	}
	ent->think(ent);
}

/*
================
G_RunFrame

世界のノンプレイヤーオブジェクトを前進させます
================
*/
void G_RunFrame(int levelTime)
{
	gentity_t* ent;

	int start;//HACK:意味ない
	int end;//HACK:意味ない

	// レベルが再開するのを待っている場合は、何もしません
	if (level.restarted)
	{
		return;
	}

	level.framenum++;
	level.previousTime = level.time;
	level.time = levelTime;
	int msec = level.time - level.previousTime;//HACK:msecは結局使ってない？

	// cvarの変更を取得します
	G_UpdateCvars();

	//
	// 割り当てられたすべてのオブジェクトを確認します
	//
	start = trap_Milliseconds();
	ent = &g_entities[0];
	for (int i = 0; i < level.num_entities; i++, ent++)
	{
		if (!ent->inuse)
		{
			continue;
		}

		// 古すぎるイベントをクリアする
		if (level.time - ent->eventTime > EVENT_VALID_MSEC)
		{
			if (ent->s.event)
			{
				ent->s.event = 0;	// &= EV_EVENT_BITS;
				if (ent->client)
				{
					ent->client->ps.externalEvent = 0;
					// 予測されるイベントをゼロに設定しないでください
					//ent->client->ps.events[0] = 0;
					//ent->client->ps.events[1] = 0;
				}
			}
			if (ent->freeAfterEvent)
			{
				// tempEntitiesまたはドロップされたアイテムは、イベント後に完全に消えます
				G_FreeEntity(ent);
				continue;
			}
			else if (ent->unlinkAfterEvent)
			{
				// リスポーンするアイテムは、ピックアップイベント後に隠れます
				ent->unlinkAfterEvent = qfalse;
				trap_UnlinkEntity(ent);
			}
		}

		// 一時的なエンティティは考えていません
		if (ent->freeAfterEvent)
		{
			continue;
		}

		if (!ent->r.linked && ent->neverFree)
		{
			continue;
		}

		if (ent->s.eType == ET_MISSILE)
		{
			G_RunMissile(ent);
			continue;
		}

		if (ent->s.eType == ET_ITEM || ent->physicsObject)
		{
			G_RunItem(ent);
			continue;
		}

		if (ent->s.eType == ET_MOVER)
		{
			G_RunMover(ent);
			continue;
		}

		if (i < MAX_CLIENTS)
		{
			G_RunClient(ent);
			continue;
		}

		G_RunThink(ent);
	}
	end = trap_Milliseconds();

	start = trap_Milliseconds();
	// プレーヤーの最終修正を実行します
	ent = &g_entities[0];
	for (int i = 0; i < level.maxclients; i++, ent++)
	{
		if (ent->inuse)
		{
			ClientEndFrame(ent);
		}
	}
	end = trap_Milliseconds();

	// トーナメントを開始する時が来たかどうかを確認します
	CheckTournament();

	// レベルを終了する時が来たかどうかを確認してください
	CheckExitRules();

	// チームステータスに更新しますか？
	CheckTeamStatus();

	// タイムアウトした場合は投票をキャンセルする
	CheckVote();

	// チームの投票を確認する
	CheckTeamVote(TEAM_RED);
	CheckTeamVote(TEAM_BLUE);

	// 変更を追跡するため
	CheckCvars();

	if (g_listEntity.integer)
	{
		for (int i = 0; i < MAX_GENTITIES; i++)
		{
			G_Printf("%4i: %s\n", i, g_entities[i].classname);
		}
		trap_Cvar_Set("g_listEntity", "0");
	}
}
