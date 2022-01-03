/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake IIIArenaのソースコードはフリーソフトウェアです。 あなたはそれを再配布することができます
および/またはフリーソフトウェアファウンデーションによって公開されている
GNUGeneral PublicLicenseの条件の下でそれを変更する。 
ライセンスのバージョン2、または（オプションで）それ以降のバージョン。

Quake III Arenaのソースコードは、役立つことを期待して配布されていますが、いかなる保証もありません。
商品性または特定目的への適合性の黙示の保証もありません。
詳細については、GNU General PublicLicenseを参照してください。

あなたはFoobarと一緒にGNUGeneral PublicLicenseのコピーを受け取っているはずです。 そうでない場合は、
Free Software Foundation、Inc.、51 Franklin St、Fifth Floor、Boston、MA 02110-1301USAにご連絡ください。
===========================================================================
*/
// vm.c -- virtual machine

/*


混合コードとデータシンボルテーブル

dllには、VM_SystemCallという1つのインポートされた関数があります。
および1つのエクスポートされた関数：実行

*/

#define VM_ONLY_LOAD_DLLS 1

#include "vm_local.h"

vm_t* currentVM = NULL; // bk001212
vm_t* lastVM = NULL; // bk001212
int vm_debugLevel;

#define	MAX_VM 3
vm_t vmTable[MAX_VM];

void VM_VmInfo_f(void);
void VM_VmProfile_f(void);

// VMポインターをCポインターに変換し、範囲が許容可能であることを確認します
void* VM_VM2C(vmptr_t p, int length)
{
	return (void*)p;
}

void VM_Debug(int level)
{
	vm_debugLevel = level;
}

void VM_Init(void)
{
	Cvar_Get("vm_cgame", "2", CVAR_ARCHIVE);	// !@# SHIP WITH SET TO 2
	Cvar_Get("vm_game", "2", CVAR_ARCHIVE);	// !@# SHIP WITH SET TO 2
	Cvar_Get("vm_ui", "2", CVAR_ARCHIVE);		// !@# SHIP WITH SET TO 2

	Cmd_AddCommand("vmprofile", VM_VmProfile_f);
	Cmd_AddCommand("vminfo", VM_VmInfo_f);

	Com_Memset(vmTable, 0, sizeof(vmTable));
}

/*
===============
VM_ValueToSymbol

プログラムカウンタ値を想定しています
===============
*/
const char* VM_ValueToSymbol(vm_t* vm, int value)
{
	static char text[MAX_TOKEN_CHARS];

	vmSymbol_t* sym = vm->symbols;
	if (!sym)
	{
		return "NO SYMBOLS";
	}

	// シンボルを見つける
	while (sym->next && sym->next->symValue <= value)
	{
		sym = sym->next;
	}

	if (value == sym->symValue)
	{
		return sym->symName;
	}

	Com_sprintf(text, sizeof(text), "%s+%i", sym->symName, value - sym->symValue);

	return text;
}

/*
===============
VM_ValueToFunctionSymbol

プロファイリングについては、この値の背後にある記号を見つけてください
===============
*/
vmSymbol_t* VM_ValueToFunctionSymbol(vm_t* vm, int value)
{
	static vmSymbol_t nullSym;

	vmSymbol_t* sym = vm->symbols;
	if (!sym)
	{
		return &nullSym;
	}

	while (sym->next && sym->next->symValue <= value)
	{
		sym = sym->next;
	}

	return sym;
}


int VM_SymbolToValue(vm_t* vm, const char* symbol)
{
	vmSymbol_t* sym;

	for (sym = vm->symbols; sym; sym = sym->next)
	{
		if (!strcmp(symbol, sym->symName))
		{
			return sym->symValue;
		}
	}
	return 0;
}

const char* VM_SymbolForCompiledPointer(vm_t* vm, void* code)
{
	if (code < (void*)vm->codeBase)
	{
		return "Before code block";
	}
	if (code >= (void*)(vm->codeBase + vm->codeLength))
	{
		return "After code block";
	}

	// それが後にある元の命令を見つける
	int i;
	for (i = 0; i < vm->codeLength; i++)
	{
		if ((void*)vm->instructionPointers[i] > code)
		{
			break;
		}
	}
	i--;

	// 次に、バイトコード命令ポインタを検索します
	return VM_ValueToSymbol(vm, i);
}

int	ParseHex(const char* text)
{
	int value = 0;
	int	c;

	while ((c = *text++) != 0)
	{
		if (c >= '0' && c <= '9')
		{
			value = value * 16 + c - '0';
			continue;
		}
		if (c >= 'a' && c <= 'f')
		{
			value = value * 16 + 10 + c - 'a';
			continue;
		}
		if (c >= 'A' && c <= 'F')
		{
			value = value * 16 + 10 + c - 'A';
			continue;
		}
	}

	return value;
}

void VM_LoadSymbols(vm_t* vm)
{	
	// 開発者でない場合はシンボルをロードしない
	if (!com_developer->integer)
	{
		return;
	}

	char name[MAX_QPATH];
	char symbols[MAX_QPATH];

	COM_StripExtension(vm->name, name);
	Com_sprintf(symbols, sizeof(symbols), "vm/%s.map", name);

	char* mapfile;
	int len = FS_ReadFile(symbols, (void**)&mapfile);
	if (!mapfile)
	{
		Com_Printf("Couldn't load symbol file: %s\n", symbols);
		return;
	}

	int numInstructions = vm->instructionPointersLength >> 2;

	// シンボルを解析します
	char* text_p = mapfile;
	vmSymbol_t** prev = &vm->symbols;
	int count = 0;

	while (1)
	{
		char* token = COM_Parse(&text_p);
		if (!token[0])
		{
			break;
		}
		int segment = ParseHex(token);
		if (segment)
		{
			COM_Parse(&text_p);
			COM_Parse(&text_p);
			continue;// コードセグメント値のみをロードする
		}

		token = COM_Parse(&text_p);
		if (!token[0])
		{
			Com_Printf("WARNING: incomplete line at end of file\n");//ファイルの終わりの不完全な行
			break;
		}
		int value = ParseHex(token);

		token = COM_Parse(&text_p);
		if (!token[0])
		{
			Com_Printf("WARNING: incomplete line at end of file\n");//ファイルの終わりの不完全な行
			break;
		}
		int chars = (int)strlen(token);
		vmSymbol_t* sym = Hunk_Alloc(sizeof(*sym) + chars, h_high);
		*prev = sym;
		prev = &sym->next;
		sym->next = NULL;

		// 値を命令番号からコードオフセットに変換します
		if (value >= 0 && value < numInstructions)
		{
			value = vm->instructionPointers[value];
		}

		sym->symValue = value;
		Q_strncpyz(sym->symName, token, chars + 1);

		count++;
	}

	vm->numSymbols = count;
	Com_Printf("%i symbols parsed from %s\n", count, symbols);
	FS_FreeFile(mapfile);
}

/*
============
VM_DllSyscall

DLLはこれを直接呼び出します

rcg010206 The horror; ホラー.

システムコールメカニズムは、スタック操作に依存して引数を取得します。 
これは、Cが「...」パラメーターを1つのクリーンチャンクで関数に渡すことができないことが原因である可能性があります。
PowerPC Linuxでは、これらのパラメーターは必ずしもスタックに渡されるとは限らないため、
（＆arg [0] == arg）は真ですが、（＆arg [1] == 2番目の関数パラメーター）は必ずしも正確ではありません。
argの値は 有効なアドレスを与えるためにスタックまたは他のスクラッチメモリに格納されますが、
次のパラメータはまだレジスタにある可能性があります。

Quakeのシステムコールシステムは、スタックが下向きに成長し、
必要なタイプが安全に署名されたintに圧縮できることも前提としています。

以下のこのハックは、引数に必要なすべての値をメモリ内の配列にコピーして、Quakeが正しい値を取得できるようにします。 
これは、おそらく標準で安全なstdargs.hマクロが使用されているため、スタックが上向きに成長するシステムでも使用できます。

署名されたintにデータ型用の十分なスペースがあることに関しては、移植を開始する前にDOOM3を待つ方がよい場合があります。 :)

元のコードは、おそらく本質的に危険ですが、すでに動作しているプラットフォームでは十分に機能しているようです。
これらのプラットフォームのパフォーマンスへの影響を追加するのではなく、元のコードが引き続き使用されています。

速度を上げるために、15個の引数を取得するだけで、syscallが実際に必要とする正確な数について心配する必要はありません。
余分なものは捨てられます。

============
*/
int QDECL VM_DllSyscall(size_t arg, ...)
{
	#if ((defined __linux__) && (defined __powerpc__))
	// rcg010206 - see commentary above
	int args[16];
	int i;
	va_list ap;

	args[0] = arg;

	va_start(ap, arg);
	for (i = 1; i < sizeof(args) / sizeof(args[i]); i++)
		args[i] = va_arg(ap, int);
	va_end(ap);

	return currentVM->systemCall(args);
	#else // original id code
	return currentVM->systemCall(&arg);
	#endif
}

/*
=================
VM_Restart

データをリロードしますが、他はすべてそのままにしておきます。
これにより、サーバーはメモリ割り当てを変更せずにmap_restartを実行できます。
=================
*/
vm_t* VM_Restart(vm_t* vm)
{
	vmHeader_t* header;
	int length;//HACK:意味のない変数
	char filename[MAX_QPATH];

	// DLLをその場で再起動することはできません
	if (vm->dllHandle)
	{
		char name[MAX_QPATH];
		int (*systemCall)(size_t * parms);

		systemCall = vm->systemCall;
		Q_strncpyz(name, vm->name, sizeof(name));

		VM_Free(vm);

		vm = VM_Create(name, systemCall, VMI_NATIVE);
		return vm;
	}

	// 画像を読み込む
	Com_Printf("VM_Restart()\n", filename);
	Com_sprintf(filename, sizeof(filename), "vm/%s.qvm", vm->name);
	Com_Printf("Loading vm file %s.\n", filename);
	length = FS_ReadFile(filename, (void**)&header);
	if (!header)
	{
		Com_Error(ERR_DROP, "VM_Restart failed.\n");
	}

	// ヘッダーをバイトスワップします
	for (int i = 0; i < sizeof(*header) / 4; i++)
	{
		((int*)header)[i] = LittleLong(((int*)header)[i]);
	}

	// 検証
	if (header->vmMagic != VM_MAGIC
		|| header->bssLength < 0
		|| header->dataLength < 0
		|| header->litLength < 0
		|| header->codeLength <= 0)
	{
		VM_Free(vm);
		Com_Error(ERR_FATAL, "%s has bad header", filename);
	}

	// すべてのデータ操作をマスクで保護できるように、次の2の累乗に切り上げます
	int dataLength = header->dataLength + header->litLength + header->bssLength;
	int count = 0;
	for (count = 0; dataLength > (1 << count); count++)
	{
	}
	dataLength = 1 << count;

	//データをクリアする
	Com_Memset(vm->dataBase, 0, dataLength);

	//初期化されたデータをコピーする
	Com_Memcpy(vm->dataBase, (byte*)header + header->dataOffset, header->dataLength + header->litLength);

	//ロングをバイトスワップ
	for (int i = 0; i < header->dataLength; i += 4)
	{
		*(int*)(vm->dataBase + i) = LittleLong(*(int*)(vm->dataBase + i));
	}

	//元のファイルを解放します
	FS_FreeFile(header);

	return vm;
}

/*
================
VM_Create

画像が.qvmで終わる場合は解釈され、そうでない場合はシステムdllとして読み込まれます。
================
*/

#define	STACK_SIZE	0x20000

vm_t* VM_Create(const char* module, int (*systemCalls)(size_t*),
				vmInterpret_t interpret)
{
	vm_t* vm;

	#if !VM_ONLY_LOAD_DLLS
	vmHeader_t* header;
	int			length;
	int			dataLength;
	char		filename[MAX_QPATH];
	#endif
	
	if (!module || !module[0] || !systemCalls)
	{
		Com_Error(ERR_FATAL, "VM_Create: bad parms");
	}

	int remaining = (int)Hunk_MemoryRemaining();

	// すでにVMがあるかどうかを確認します
	for (int i = 0; i < MAX_VM; i++)
	{
		if (!Q_stricmp(vmTable[i].name, module))
		{
			vm = &vmTable[i];
			return vm;
		}
	}

	// フリーのVMを探す
	int count = 0;
	for (count = 0; count < MAX_VM; count++)
	{
		if (!vmTable[count].name[0])//フリーのVMがあった
		{
			break;
		}

	}

	if (count == MAX_VM)
	{
		Com_Error(ERR_FATAL, "VM_Create: no free vm_t");//フリーのvm_tはありません
	}

	vm = &vmTable[count];//フリーのVMのアドレスを取得

	Q_strncpyz(vm->name, module, sizeof(vm->name));
	vm->systemCall = systemCalls;

	// @pjb: QVMコンパイラとVMのX64ビルドを取得するまで、DLLを強制的にロードします。
	#if VM_ONLY_LOAD_DLLS
	Com_Printf("Loading dll file %s.\n", vm->name);
	vm->dllHandle = Sys_LoadDll(module, vm->fqpath, &vm->entryPoint, VM_DllSyscall);
	if (vm->dllHandle)
	{
		return vm;
	}

	Com_Printf("Failed.\n");
	return NULL;

	#else
		// never allow dll loading with a demo
	if (interpret == VMI_NATIVE)
	{
		if (Cvar_VariableValue("fs_restrict"))
		{
			interpret = VMI_COMPILED;
		}
	}

	if (interpret == VMI_NATIVE)
	{
		// try to load as a system dll
		Com_Printf("Loading dll file %s.\n", vm->name);
		vm->dllHandle = Sys_LoadDll(module, vm->fqpath, &vm->entryPoint, VM_DllSyscall);
		if (vm->dllHandle)
		{
			return vm;
		}

		Com_Printf("Failed to load dll, looking for qvm.\n");
		interpret = VMI_COMPILED;
	}

	// load the image
	Com_sprintf(filename, sizeof(filename), "vm/%s.qvm", vm->name);
	Com_Printf("Loading vm file %s.\n", filename);
	length = FS_ReadFile(filename, (void**)&header);
	if (!header)
	{
		Com_Printf("Failed.\n");
		VM_Free(vm);
		return NULL;
	}

	// byte swap the header
	for (i = 0; i < sizeof(*header) / 4; i++)
	{
		((int*)header)[i] = LittleLong(((int*)header)[i]);
	}

	// validate
	if (header->vmMagic != VM_MAGIC
		|| header->bssLength < 0
		|| header->dataLength < 0
		|| header->litLength < 0
		|| header->codeLength <= 0)
	{
		VM_Free(vm);
		Com_Error(ERR_FATAL, "%s has bad header", filename);
	}

	// round up to next power of 2 so all data operations can
	// be mask protected
	dataLength = header->dataLength + header->litLength + header->bssLength;
	for (i = 0; dataLength > (1 << i); i++)
	{
	}
	dataLength = 1 << i;

	// allocate zero filled space for initialized and uninitialized data
	vm->dataBase = Hunk_Alloc(dataLength, h_high);
	vm->dataMask = dataLength - 1;

	// copy the intialized data
	Com_Memcpy(vm->dataBase, (byte*)header + header->dataOffset, header->dataLength + header->litLength);

	// byte swap the longs
	for (i = 0; i < header->dataLength; i += 4)
	{
		*(int*)(vm->dataBase + i) = LittleLong(*(int*)(vm->dataBase + i));
	}

	// allocate space for the jump targets, which will be filled in by the compile/prep functions
	vm->instructionPointersLength = header->instructionCount * 4;
	vm->instructionPointers = Hunk_Alloc(vm->instructionPointersLength, h_high);

	// copy or compile the instructions
	vm->codeLength = header->codeLength;

	if (interpret >= VMI_COMPILED)
	{
		vm->compiled = qtrue;
		VM_Compile(vm, header);
	}
	else
	{
		vm->compiled = qfalse;
		VM_PrepareInterpreter(vm, header);
	}

	// free the original file
	FS_FreeFile(header);

	// load the map file
	VM_LoadSymbols(vm);

	// the stack is implicitly at the end of the image
	vm->programStack = vm->dataMask + 1;
	vm->stackBottom = vm->programStack - STACK_SIZE;

	Com_Printf("%s loaded in %d bytes on the hunk\n", module, remaining - Hunk_MemoryRemaining());

	return vm;
	#endif
}

void VM_Free(vm_t* vm)
{
	if (vm->dllHandle)
	{
		Sys_UnloadDll(vm->dllHandle);
		Com_Memset(vm, 0, sizeof(*vm));
	}

	#if 0	// ハンクによって自動的に解放されるようになりました
	if (vm->codeBase)
	{
		Z_Free(vm->codeBase);
	}
	if (vm->dataBase)
	{
		Z_Free(vm->dataBase);
	}
	if (vm->instructionPointers)
	{
		Z_Free(vm->instructionPointers);
	}
	#endif

	Com_Memset(vm, 0, sizeof(*vm));

	currentVM = NULL;
	lastVM = NULL;
}

void VM_Clear(void)
{
	for (int i = 0; i < MAX_VM; i++)
	{
		if (vmTable[i].dllHandle)
		{
			Sys_UnloadDll(vmTable[i].dllHandle);
		}
		Com_Memset(&vmTable[i], 0, sizeof(vm_t));
	}
	currentVM = NULL;
	lastVM = NULL;
}

void* VM_ArgPtr(size_t intValue)
{
	if (!intValue)
	{
		return NULL;
	}

	// bk001220 - 再接続時にcurrentVMがありません
	if (currentVM == NULL)
	{
		return NULL;
	}

	if (currentVM->entryPoint)
	{
		return (void*)(currentVM->dataBase + intValue);
	}
	else
	{
		return (void*)(currentVM->dataBase + (intValue & currentVM->dataMask));
	}
}

void* VM_ExplicitArgPtr(vm_t* vm, size_t intValue)
{
	if (!intValue)
	{
		return NULL;
	}

	// bk010124 - ここでも再接続時にcurrentVMがありませんか？
	if (currentVM == NULL)
	{
		return NULL;
	}

	if (vm->entryPoint)
	{
		return (void*)(vm->dataBase + intValue);
	}
	else
	{
		return (void*)(vm->dataBase + (intValue & vm->dataMask));
	}
}


/*
==============
VM_Call

システムコール時に、スタックは次のようになります。

sp+32	parm1
sp+28	parm0
sp+24	return value
sp+20	return address
sp+16	local1
sp+14	local0
sp+12	arg1
sp+8	arg0
sp+4	return stack
sp		return address

インタプリタされた関数はすぐにOP_ENTER命令を実行し、spからローカルのスペースを減算します
==============
*/
#define	MAX_STACK	256
#define	STACK_MASK	(MAX_STACK-1)

int	QDECL VM_Call(vm_t* vm, int callnum, ...)
{
	vm_t* oldVM;
	int r = 0;
	int args[16];
	va_list ap;

	if (!vm)
	{
		Com_Error(ERR_FATAL, "VM_Call with NULL vm");
	}

	oldVM = currentVM;
	currentVM = vm;
	lastVM = vm;

	if (vm_debugLevel)
	{
		Com_Printf("VM_Call( %i )\n", callnum);
	}

	// dllがロードされている場合は、直接呼び出します
	if (vm->entryPoint)
	{
		//rcg010207 -  このファイルのVM_DllSyscall（）の上部にある論文を参照してください。
		//可変長引数のリストを抽出する
		va_start(ap, callnum);
		for (int i = 0; i < sizeof(args) / sizeof(args[i]); i++)
		{
			args[i] = va_arg(ap, int);
		}
		va_end(ap);

		r = vm->entryPoint(callnum, args[0], args[1], args[2], args[3],
						   args[4], args[5], args[6], args[7],
						   args[8], args[9], args[10], args[11],
						   args[12], args[13], args[14], args[15]);

	#if !VM_ONLY_LOAD_DLLS
	}
	else if (vm->compiled)
	{
		r = VM_CallCompiled(vm, &callnum);
	}
	else
	{
		r = VM_CallInterpreted(vm, &callnum);
	}
	#else
	}
	else
	{
		Sys_Error("Invalid DLL function call");
	}
	#endif

	if (oldVM != NULL) // bk001220 - assert(currentVM!=NULL) for oldVM==NULL
	{
		currentVM = oldVM;
	}
	return r;
}

//=================================================================

static int QDECL VM_ProfileSort(const void* a, const void* b)
{
	vmSymbol_t* sa = *(vmSymbol_t**)a;
	vmSymbol_t* sb = *(vmSymbol_t**)b;

	if (sa->profileCount < sb->profileCount)
	{
		return -1;
	}
	if (sa->profileCount > sb->profileCount)
	{
		return 1;
	}
	return 0;
}

void VM_VmProfile_f(void)
{
	if (!lastVM)
	{
		return;
	}

	vm_t* vm = lastVM;

	if (!vm->numSymbols)
	{
		return;
	}

	vmSymbol_t** sorted = Z_Malloc(vm->numSymbols * sizeof(*sorted));
	sorted[0] = vm->symbols;
	double total = sorted[0]->profileCount;
	for (int i = 1; i < vm->numSymbols; i++)
	{
		sorted[i] = sorted[i - 1]->next;
		total += sorted[i]->profileCount;
	}

	qsort(sorted, vm->numSymbols, sizeof(*sorted), VM_ProfileSort);

	for (int i = 0; i < vm->numSymbols; i++)
	{
		vmSymbol_t* sym = sorted[i];
		int perc = 100 * (float)sym->profileCount / total;
		Com_Printf("%2i%% %9i %s\n", perc, sym->profileCount, sym->symName);
		sym->profileCount = 0;
	}

	Com_Printf("    %9.0f total\n", total);

	Z_Free(sorted);
}

void VM_VmInfo_f(void)
{
	Com_Printf("Registered virtual machines:\n");
	for (int i = 0; i < MAX_VM; i++)
	{
		vm_t* vm = &vmTable[i];
		if (!vm->name[0])
		{
			break;
		}
		Com_Printf("%s : ", vm->name);
		if (vm->dllHandle)
		{
			Com_Printf("native\n");
			continue;
		}
		if (vm->compiled)
		{
			Com_Printf("compiled on load\n");
		}
		else
		{
			Com_Printf("interpreted\n");
		}
		Com_Printf("    code length : %7i\n", vm->codeLength);
		Com_Printf("    table length: %7i\n", vm->instructionPointersLength);
		Com_Printf("    data length : %7i\n", vm->dataMask + 1);
	}
}

/*
===============
VM_LogSyscalls

vmコンパイラのデバッグ中にこれへの呼び出しを挿入します
===============
*/
void VM_LogSyscalls(int* args)
{
	static int callnum;
	static FILE* f;

	if (!f)
	{
		f = fopen("syscalls.log", "w");
	}
	callnum++;
	fprintf(f, "%i: %i (%i) = %i %i %i %i\n", callnum, args - (int*)currentVM->dataBase,
			args[0], args[1], args[2], args[3], args[4]);
}

#ifdef oDLL_ONLY // bk010215 - for DLL_ONLY dedicated servers/builds w/o VM
int	VM_CallCompiled(vm_t* vm, int* args)
{
	return(0);
}

void VM_Compile(vm_t* vm, vmHeader_t* header)
{
}
#endif // DLL_ONLY
