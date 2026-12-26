/* Panos's procedures. Made by tools/make-panos-h.py: don't change it here.
 * A STRING is its characters and its length, and has no 0 at its end. A negative result is an error.
 * Call them by name, not through pointers. In the link command, put panos before c: link prog,PanosLib:pcc.* panos,c,pas */
#ifndef _PANOS_H
#define _PANOS_H
#define _P __attribute__((stdcall))
struct BTim { unsigned Low, High; };	/* 1/100 s since 1900 */
struct FileData { unsigned Load, Execute, Length, Attributes; };
struct InfoRec { int IsDirectory; struct FileData File; struct BTim DateStamp; };
struct StoreInfo { void *Heap; unsigned Size, Free, LargestFree, ModuleFree, LargestModuleFree; };
struct IOCapabilities { unsigned Operations, Width, Height; };
struct ENVIRONMENT;
typedef void (*PROCEDURE)();
/* Error */
int GetErrorMessage(char *DetectingFacility, unsigned DetectingFacilitySize, unsigned *DetectingFacilityLength, char *InterfaceFacility, unsigned InterfaceFacilitySize, unsigned *InterfaceFacilityLength, char *Message, unsigned MessageSize, unsigned *MessageLength, int Error) _P;
int SetErrorInformation(int Error, const char *Information, unsigned InformationLength) _P;
int GetErrorInformation(char *Information, unsigned InformationSize, unsigned *InformationLength, int Error) _P;
/* DecodeArg */
int ArgumentInit(int *Handle, const char *KeyString, unsigned KeyStringLength, int InputWanted, int OutputWanted, const char *Identification, unsigned IdentificationLength, PROCEDURE HelpProcedure) _P;
int DecodeInit(int *Handle, const char *KeyString, unsigned KeyStringLength, const char *ArgString, unsigned ArgStringLength) _P;
int GetStringArg(char *Arg, unsigned ArgSize, unsigned *ArgLength, const char *ArgumentName, unsigned ArgumentNameLength, unsigned Index, int Handle) _P;
int GetStateArg(int *Arg, const char *ArgumentName, unsigned ArgumentNameLength, int Handle) _P;
int GetBooleanArg(int *Arg, const char *ArgumentName, unsigned ArgumentNameLength, unsigned Index, int Handle) _P;
int GetIntegerArg(int *IntegerArg, const char *ArgumentName, unsigned ArgumentNameLength, unsigned Index, int Handle) _P;
int GetCardinalArg(unsigned *CardinalArg, const char *ArgumentName, unsigned ArgumentNameLength, unsigned Index, int Handle) _P;
int GetNumberOfValues(unsigned *Number, const char *ArgName, unsigned ArgNameLength, int Handle) _P;
int GetPresence(int *Present, const char *ArgName, unsigned ArgNameLength, int Handle) _P;
int Substitute(char *SubstitutedString, unsigned SubstitutedStringSize, unsigned *SubstitutedStringLength, const char *String, unsigned StringLength, int Handle) _P;
int DecodeEnd(int Handle) _P;
/* Convert */
int StringToInteger(int *IntegerResult, const char *SourceString, unsigned SourceStringLength) _P;
int StringToCardinal(unsigned *CardinalResult, const char *SourceString, unsigned SourceStringLength) _P;
int IntegerToString(char *ResultString, unsigned ResultStringSize, unsigned *ResultStringLength, int Number, unsigned TheBase) _P;
int CardinalToString(char *ResultString, unsigned ResultStringSize, unsigned *ResultStringLength, unsigned Number, unsigned TheBase) _P;
int BooleanToString(char *ResultString, unsigned ResultStringSize, unsigned *ResultStringLength, int Bool) _P;
int StringToBoolean(int *BooleanResult, const char *SourceString, unsigned SourceStringLength) _P;
/* Store */
int Allocate(void **BlockPointer, int Size) _P;
int AllocateWithTag(void **BlockPointer, int Size, int Tag) _P;
int SetStoreTag(int Tag) _P;
int Deallocate(void *BlockPointer) _P;
int DeallocateGroup(int Tag) _P;
int GetNewTag(void) _P;
int ReturnTag(int Tag) _P;
int DeallocateTop(void *BlockAddress, void *SplitAddress) _P;
int DeallocateBottom(void *BlockAddress, void *SplitAddress) _P;
int SetHeapEnd(void *HeapEnd) _P;
int ResetHeapEnd(void) _P;
extern void *CurrentHeapEnd;
int GetStoreInformation(struct StoreInfo *StoreInformation) _P;
/* IO */
int FindInput(const char *Destination, unsigned DestinationLength) _P;
int FindOutput(const char *Destination, unsigned DestinationLength) _P;
int FindUpdate(const char *Destination, unsigned DestinationLength) _P;
int CloseStream(unsigned Stream) _P;
int SelectInput(unsigned Stream) _P;
int SelectOutput(unsigned Stream) _P;
int SelectUpdate(unsigned Stream) _P;
int SetErrorStream(unsigned Stream) _P;
int SetControlStream(unsigned Stream) _P;
int InputStream(void) _P;
int OutputStream(void) _P;
int ErrorStream(void) _P;
int ControlStream(void) _P;
int WriteByte(unsigned Byte) _P;
int ReadByte(void) _P;
int CurrentByte(void) _P;
int BlockRead(unsigned *BytesRead, unsigned Blength, void *Buffer) _P;
int BlockWrite(unsigned *BytesWritten, unsigned Blength, const void *Buffer) _P;
int SWriteByte(unsigned Stream, unsigned Byte) _P;
int SReadByte(unsigned Stream) _P;
int SCurrentByte(unsigned Stream) _P;
int SBlockRead(unsigned *BytesRead, unsigned Stream, unsigned Blength, void *Buffer) _P;
int SBlockWrite(unsigned *BytesWritten, unsigned Stream, unsigned Blength, const void *Buffer) _P;
int GetFileOffset(unsigned *Offset, unsigned Stream) _P;
int SetFileOffset(unsigned Stream, unsigned Offset) _P;
int BytesOutstanding(unsigned *Available, unsigned Stream) _P;
int EndOfFile(unsigned Stream) _P;
int FlushOutput(void) _P;
int SFlushOutput(unsigned Stream) _P;
int DeviceType(struct IOCapabilities *Capabilities, const char *Name, unsigned NameLength) _P;
int StreamType(struct IOCapabilities *Capabilities, unsigned Stream) _P;
int SetTabs(const char *TabStops, unsigned TabStopsLength) _P;
int GetTabs(char *TabStops, unsigned TabStopsSize, unsigned *TabStopsLength) _P;
/* File */
int GetDateStamp(struct BTim *DateStamp, const char *FileName, unsigned FileNameLength) _P;
int SetDateStamp(const char *FileName, unsigned FileNameLength, const struct BTim *DateStamp) _P;
int Touch(const char *FileName, unsigned FileNameLength) _P;
int RenameFile(const char *OldName, unsigned OldNameLength, const char *NewName, unsigned NewNameLength) _P;
int DeleteFile(const char *FileName, unsigned FileNameLength) _P;
int PhysicalFileName(char *FilingSystem, unsigned FilingSystemSize, unsigned *FilingSystemLength, char *PhysicalName, unsigned PhysicalNameSize, unsigned *PhysicalNameLength, const char *FileName, unsigned FileNameLength) _P;
int SetWorkingDirectory(const char *Path, unsigned PathLength) _P;
int GetWorkingDirectory(char *Path, unsigned PathSize, unsigned *PathLength) _P;
int LoadFile(const char *FileName, unsigned FileNameLength, unsigned BufferSize, void *Buffer) _P;
int SaveFile(const char *FileName, unsigned FileNameLength, unsigned BufferSize, const void *Buffer) _P;
int PhysicalDirRead(const char *DirName, unsigned DirNameLength, PROCEDURE UserProcedure, int Argument) _P;
int InitDirRead(int *Handle, const char *DirName, unsigned DirNameLength, int ReadInfo, int TargetIsDir, const char *Target, unsigned TargetLength) _P;
int GetDirEntry(char *FileName, unsigned FileNameSize, unsigned *FileNameLength, struct InfoRec *Information, unsigned Index, int Handle) _P;
int EndDirRead(int Handle) _P;
int IsWild(const char *FileName, unsigned FileNameLength) _P;
int FileReplace(char *CorrInstanceB, unsigned CorrInstanceBSize, unsigned *CorrInstanceBLength, const char *WildA, unsigned WildALength, const char *InstanceA, unsigned InstanceALength, const char *WildB, unsigned WildBLength) _P;
int Expand(const char *WildName, unsigned WildNameLength, PROCEDURE ProcessProc, int ProcessArg, int TargetIsDir) _P;
int GetFileInformation(struct FileData *CatalogueInfo, struct BTim *DateStamp, const char *FileName, unsigned FileNameLength) _P;
int SetFileInformation(const char *FileName, unsigned FileNameLength, const struct FileData *CatalogueInfo, const struct BTim *DateStamp) _P;
int CreateFile(const char *FileName, unsigned FileNameLength, unsigned Size) _P;
int CreateDirectory(const char *Name, unsigned NameLength) _P;
/* Loader */
int DeclareProc(const char *ModuleName, unsigned ModuleNameLength, const char *ProcedureName, unsigned ProcedureNameLength, PROCEDURE NormalForm, PROCEDURE EventForm) _P;
int DeclareData(const char *ModuleName, unsigned ModuleNameLength, const char *DataName, unsigned DataNameLength, void *Item) _P;
/* Random */
unsigned Random(void) _P;
void SetRandomSeed(unsigned Seed) _P;
/* TimeAndDate */
int BinaryTime(struct BTim *BinaryTime) _P;
int SetBinaryTime(const struct BTim *BinaryTime) _P;
int BinaryTimeOfStandardTime(struct BTim *BinaryTime, const char *STime, unsigned STimeLength) _P;
int BinaryTimeOfTextualTime(struct BTim *BinaryTime, const char *TTime, unsigned TTimeLength) _P;
int StandardTimeOfBinaryTime(char *STime, unsigned STimeSize, unsigned *STimeLength, const struct BTim *BinaryTime) _P;
int TextualTimeOfBinaryTime(char *TTime, unsigned TTimeSize, unsigned *TTimeLength, const struct BTim *BinaryTime) _P;
int Time(char *TheTime, unsigned TheTimeSize, unsigned *TheTimeLength) _P;
int StandardTime(char *TheTime, unsigned TheTimeSize, unsigned *TheTimeLength) _P;
int Date(char *TheDate, unsigned TheDateSize, unsigned *TheDateLength) _P;
int TimeAndDate(char *TheTimeAndDate, unsigned TheTimeAndDateSize, unsigned *TheTimeAndDateLength) _P;
/* Handler */
void Signal(int Cause, void *Buffer) _P;
int CallHandler(unsigned CallType, int AdditionalParameter, struct ENVIRONMENT *CurrentEnvironment, struct ENVIRONMENT *ExceptionEnvironment) _P;
int DeclareConditionHandler(PROCEDURE ConditionHandler) _P;
int DeclareEventHandler(PROCEDURE NewHandler, unsigned Event, unsigned Action, unsigned Handle) _P;
int RemoveEventHandler(PROCEDURE Handler, unsigned Event, unsigned Handle) _P;
int EventStatus(unsigned Event) _P;
int SetEventStatus(unsigned Event, int Enable) _P;
/* GlobalString */
int SetGlobalString(const char *GlobalStringName, unsigned GlobalStringNameLength, const char *GlobalStringValue, unsigned GlobalStringValueLength) _P;
int GetGlobalString(char *GlobalStringValue, unsigned GlobalStringValueSize, unsigned *GlobalStringValueLength, const char *GlobalStringName, unsigned GlobalStringNameLength) _P;
int DeleteGlobalString(const char *StringName, unsigned StringNameLength) _P;
int GetGlobalStringName(char *Name, unsigned NameSize, unsigned *NameLength, unsigned Index) _P;
/* Program */
int Call(const char *FileName, unsigned FileNameLength, const char *ProcedureName, unsigned ProcedureNameLength, const char *Arguments, unsigned ArgumentsLength) _P;
int Run(const char *Name, unsigned NameLength, const char *Arguments, unsigned ArgumentsLength) _P;
int Obey(const char *CommandFileName, unsigned CommandFileNameLength, const char *Arguments, unsigned ArgumentsLength) _P;
int Invoke(const char *Name, unsigned NameLength, const char *Arguments, unsigned ArgumentsLength) _P;
int CallRunOrObey(const char *Name, unsigned NameLength, const char *ObjectName, unsigned ObjectNameLength, const char *ArgumentString, unsigned ArgumentStringLength) _P;
int SetKnownCommandsPath(const char *Path, unsigned PathLength) _P;
void Stop(int Result) _P;
unsigned Name(char *ProgramName, unsigned ProgramNameSize) _P;
unsigned FileName(char *ProgramName, unsigned ProgramNameSize) _P;
unsigned Arguments(char *Arguments, unsigned ArgumentsSize) _P;
int Verbosity(void) _P;
int IdentifyRequired(int Handle, int ErrorCode) _P;
int HelpRequired(int Handle, int ErrorCode) _P;
int SwitchRequired(const char *Name, unsigned NameLength, int Handle, int Default) _P;
int VerbosityRequired(int Handle) _P;
/* Command */
int InterpretString(const char *CommandLine, unsigned CommandLineLength) _P;
int InterpretCommands(void) _P;
/* Wild */
int Match(int *Matched, const char *Wild, unsigned WildLength, const char *Name, unsigned NameLength) _P;
int Replace(char *Substituted, unsigned SubstitutedSize, unsigned *SubstitutedLength, const char *Wild, unsigned WildLength, const char *Match, unsigned MatchLength, const char *Template, unsigned TemplateLength) _P;
/* BBC */
int OSByte(unsigned *Result1, unsigned *Result2, int *CBit, unsigned ByteNo, unsigned Param1, unsigned Param2) _P;
int OSWord(unsigned OSWdNo, void *ParamBlock) _P;
int OSFile(unsigned OSFileNo, const char *Name, unsigned NameLength, void *ParamBlock) _P;
#undef _P
#endif
