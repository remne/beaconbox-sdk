// Copyright BeaconBox.

#include "BeaconBox/Lobby.h"

#include "BeaconBox/Joining.h"
#include "BeaconBoxServer.h"
#include "BeaconBoxSubsystem.h"
#include "Course/Courses.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Menu/MenuMode.h"
#include "Race/RaceSeries.h"

DEFINE_LOG_CATEGORY_STATIC(LogLobby, Log, All);

#define LOCTEXT_NAMESPACE "Skyline"

namespace
{
	/** A full race. */
	constexpr int32 MostMembers = 8;
	const FString CourseKey(TEXT("course"));
	const FString RacesKey(TEXT("races"));
	const FString TeamsKey(TEXT("teams"));
	const FString TeamKey(TEXT("team"));
	const FString ReadyKey(TEXT("ready"));
	const FString Yes(TEXT("yes"));
	const FString No(TEXT("no"));
	const FString On(TEXT("on"));
	const FString Off(TEXT("off"));
}

void ULobby::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get();
	BeaconBox->OnLobbyEntered.AddDynamic(this, &ULobby::Entered);
	BeaconBox->OnLobbyChanged.AddDynamic(this, &ULobby::Changed);
	BeaconBox->OnLobbySettingsChanged.AddDynamic(this, &ULobby::SettingsChanged);
	BeaconBox->OnLobbyMemberJoined.AddDynamic(this, &ULobby::MemberJoined);
	BeaconBox->OnLobbyMemberChanged.AddDynamic(this, &ULobby::MemberChanged);
	BeaconBox->OnLobbyMemberLeft.AddDynamic(this, &ULobby::MemberLeft);
	BeaconBox->OnLobbyOwnerChanged.AddDynamic(this, &ULobby::OwnerChanged);
	BeaconBox->OnLobbyMatchStarted.AddDynamic(this, &ULobby::MatchStarted);
	BeaconBox->OnLobbyMatchEnded.AddDynamic(this, &ULobby::MatchEnded);
	BeaconBox->OnLobbyLeft.AddDynamic(this, &ULobby::Left);
}

void ULobby::Deinitialize()
{
	if (UBeaconBoxSubsystem* BeaconBox = UBeaconBoxSubsystem::Get())
	{
		BeaconBox->OnLobbyEntered.RemoveAll(this);
		BeaconBox->OnLobbyChanged.RemoveAll(this);
		BeaconBox->OnLobbySettingsChanged.RemoveAll(this);
		BeaconBox->OnLobbyMemberJoined.RemoveAll(this);
		BeaconBox->OnLobbyMemberChanged.RemoveAll(this);
		BeaconBox->OnLobbyMemberLeft.RemoveAll(this);
		BeaconBox->OnLobbyOwnerChanged.RemoveAll(this);
		BeaconBox->OnLobbyMatchStarted.RemoveAll(this);
		BeaconBox->OnLobbyMatchEnded.RemoveAll(this);
		BeaconBox->OnLobbyLeft.RemoveAll(this);
	}
	Super::Deinitialize();
}

bool ULobby::IsIn() const
{
	FBeaconBoxLobby Now;
	return UBeaconBoxSubsystem::Get()->GetLobby(Now);
}

bool ULobby::IsOwner() const
{
	return UBeaconBoxSubsystem::Get()->IsLobbyOwner();
}

const FBeaconBoxLobbyMember* ULobby::Me() const
{
	return Lobby.FindMember(UBeaconBoxSubsystem::Get()->GetUserId());
}

bool ULobby::IsReady(const FBeaconBoxLobbyMember& Member)
{
	return Member.Values.FindRef(ReadyKey) == Yes;
}

int32 ULobby::TeamOf(const FBeaconBoxLobbyMember& Member)
{
	return Member.Values.FindRef(TeamKey) == TEXT("1") ? 1 : 0;
}

FString ULobby::GetCourse() const
{
	return Lobby.Settings.FindRef(CourseKey);
}

int32 ULobby::GetRaces() const
{
	return FMath::Clamp(FCString::Atoi(*Lobby.Settings.FindRef(RacesKey)), MinRaces, MaxRaces);
}

bool ULobby::HasTeams() const
{
	return Lobby.Settings.FindRef(TeamsKey) == On;
}

bool ULobby::IsEveryoneReady() const
{
	return Lobby.Members.Num() > 1 && !Lobby.Members.ContainsByPredicate([](const FBeaconBoxLobbyMember& Member) { return !IsReady(Member); });
}

void ULobby::Create()
{
	const TMap<FString, FString> Settings{
		{ CourseKey, Courses::All()[0].Id },
		{ RacesKey, FString::FromInt(MinRaces) },
		{ TeamsKey, Off },
	};
	UBeaconBoxSubsystem::Get()->CreateLobby(MostMembers, EBeaconBoxLobbyPrivacy::Friends, Settings, Report());
}

void ULobby::Join(const FString& LobbyId)
{
	UBeaconBoxSubsystem::Get()->JoinLobby(LobbyId, Report());
}

void ULobby::Leave()
{
	UBeaconBoxSubsystem::Get()->LeaveLobby();
}

void ULobby::Find()
{
	FBeaconBoxLobbySearch Search;
	Search.bWithSpace = true;
	UBeaconBoxSubsystem::Get()->ListLobbies(Search, FBeaconBoxLobbiesRead::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const TArray<FBeaconBoxLobby>& Lobbies, int32)
	{
		Found = Result.IsOk() ? Lobbies : TArray<FBeaconBoxLobby>();
		OnChanged.Broadcast();
	}));
}

void ULobby::NextCourse()
{
	const TArray<FCourse>& All = Courses::All();
	const int32 Here = All.IndexOfByPredicate([this](const FCourse& Course) { return Course.Id == GetCourse(); });
	SetSetting(CourseKey, All[(Here + 1) % All.Num()].Id);
}

void ULobby::NextRaces()
{
	SetSetting(RacesKey, FString::FromInt(GetRaces() == MaxRaces ? MinRaces : GetRaces() + 1));
}

void ULobby::SwitchTeams()
{
	SetSetting(TeamsKey, HasTeams() ? Off : On);
}

void ULobby::NextPrivacy()
{
	const EBeaconBoxLobbyPrivacy Next = Lobby.Privacy == EBeaconBoxLobbyPrivacy::Friends ? EBeaconBoxLobbyPrivacy::Public
		: Lobby.Privacy == EBeaconBoxLobbyPrivacy::Public ? EBeaconBoxLobbyPrivacy::Invited
		: EBeaconBoxLobbyPrivacy::Friends;
	UBeaconBoxSubsystem::Get()->SetLobbySettings({}, Next, 0, Report());
}

void ULobby::Kick(const FString& UserId)
{
	UBeaconBoxSubsystem::Get()->KickMember(UserId);
}

void ULobby::SwitchReady()
{
	const FBeaconBoxLobbyMember* Mine = Me();
	SetValue(ReadyKey, Mine != nullptr && IsReady(*Mine) ? No : Yes);
}

void ULobby::SwitchTeam()
{
	const FBeaconBoxLobbyMember* Mine = Me();
	SetValue(TeamKey, Mine != nullptr && TeamOf(*Mine) == 1 ? TEXT("0") : TEXT("1"));
}

void ULobby::StartHere()
{
	const FCourse* Course = Courses::All().FindByPredicate([this](const FCourse& Each) { return Each.Id == GetCourse(); });
	if (!IsOwner() || Course == nullptr)
	{
		return;
	}
	TMap<FString, int32> Teams;
	for (const FBeaconBoxLobbyMember& Member : Lobby.Members)
	{
		Teams.Add(Member.UserId, TeamOf(Member));
	}
	GetGameInstance()->GetSubsystem<URaceSeries>()->Start(GetRaces(), HasTeams(), HasTeams() ? Teams : TMap<FString, int32>());
	bHosting = true;
	AMenuMode::HostRace(*GetGameInstance()->GetWorld(), *Course);
}

void ULobby::Hosted()
{
	if (!bHosting)
	{
		return;
	}
	bHosting = false;
	const UWorld* World = GetGameInstance()->GetWorld();
	UBeaconBoxSubsystem::Get()->HostLobbyMatch(World->URL.Port, UBeaconBoxServer::Get()->GetQueryPort(), false, FBeaconBoxLobbyRead::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const FBeaconBoxLobby&)
	{
		// BeaconBox may refuse, for example a listen server when the game allows none.
		// Nobody was sent here: the owner goes back to the lobby and reads why.
		if (!Result.IsOk())
		{
			GetGameInstance()->GetSubsystem<URaceSeries>()->Stop();
			Tell(FText::Format(LOCTEXT("NotStarted", "THE RACE DID NOT START: {0}"), FText::FromString(Result.Message.ToUpper())));
			AMenuMode::Open(*GetGameInstance()->GetWorld());
		}
	}));
}

void ULobby::StartOn(const FBeaconBoxServerEntry& Server)
{
	UBeaconBoxSubsystem::Get()->StartLobbyMatch(Server.Connect(), Server.ServerId, false, Report());
}

void ULobby::EndMatch()
{
	if (IsOwner() && Lobby.bInMatch)
	{
		UBeaconBoxSubsystem::Get()->EndLobbyMatch(Report());
	}
}

void ULobby::Entered(const FBeaconBoxLobby& NewLobby)
{
	Lobby = NewLobby;
	const FBeaconBoxLobbyMember* Mine = Me();
	if (Mine != nullptr && Mine->Values.IsEmpty())
	{
		// A newcomer races for the smaller team and is not ready yet.
		const int32 Gold = NewLobby.Members.FilterByPredicate([](const FBeaconBoxLobbyMember& Member) { return Member.Values.FindRef(TeamKey) == TEXT("1"); }).Num();
		const int32 Placed = NewLobby.Members.FilterByPredicate([](const FBeaconBoxLobbyMember& Member) { return Member.Values.Contains(TeamKey); }).Num();
		UBeaconBoxSubsystem::Get()->SetMemberValues({ { TeamKey, Gold * 2 < Placed ? TEXT("1") : TEXT("0") }, { ReadyKey, No } }, Report());
	}
	Tell(LOCTEXT("Entered", "IN THE LOBBY"));
	if (IsRacing())
	{
		AMenuMode::Open(*GetGameInstance()->GetWorld());
	}
	OnEntered.Broadcast();
}

void ULobby::Changed(const FBeaconBoxLobby& NewLobby)
{
	// The whole lobby after the events of one change.
	Lobby = NewLobby;
	for (const FBeaconBoxLobbyMember& Member : Lobby.Members)
	{
		Names.Add(Member.UserId, Member.GamerTag);
	}
	OnChanged.Broadcast();
}

void ULobby::SettingsChanged(const FBeaconBoxLobby& NewLobby)
{
	UE_LOG(LogLobby, Log, TEXT("The lobby's settings changed: %d"), NewLobby.Settings.Num());
	Tell(LOCTEXT("SettingsChanged", "THE OWNER CHANGED THE SERIES"));
}

void ULobby::MemberJoined(const FBeaconBoxLobbyMember& Member)
{
	Tell(FText::Format(LOCTEXT("Joined", "{0} JOINED"), FText::FromString(Member.GamerTag.ToUpper())));
}

void ULobby::MemberChanged(const FBeaconBoxLobbyMember& Member)
{
	const FText Name = FText::FromString(Member.GamerTag.ToUpper());
	Tell(IsReady(Member) ? FText::Format(LOCTEXT("Ready", "{0} IS READY"), Name) : FText::Format(LOCTEXT("NotReady", "{0} IS NOT READY"), Name));
}

void ULobby::MemberLeft(const FString& UserId)
{
	Tell(FText::Format(LOCTEXT("MemberLeft", "{0} LEFT"), FText::FromString(NameOf(UserId).ToUpper())));
}

void ULobby::OwnerChanged(const FString& UserId)
{
	Tell(FText::Format(LOCTEXT("Owner", "{0} OWNS THE LOBBY NOW"), FText::FromString(NameOf(UserId).ToUpper())));
}

void ULobby::MatchStarted(const FBeaconBoxJoinRequest& Match)
{
	// The address of the match: the owner's PC or a server.
	GetGameInstance()->GetSubsystem<UJoining>()->Go(Match);
}

void ULobby::MatchEnded()
{
	Tell(LOCTEXT("MatchEnded", "BACK IN THE LOBBY"));
	GetGameInstance()->GetSubsystem<URaceSeries>()->Stop();
	if (IsRacing())
	{
		// The host's game closed the race: that is no problem to show.
		GetGameInstance()->GetSubsystem<UJoining>()->GiveUp();
		AMenuMode::Open(*GetGameInstance()->GetWorld());
	}
}

void ULobby::Left(const FString& LobbyId, EBeaconBoxLobbyLeftReason Reason)
{
	UE_LOG(LogLobby, Log, TEXT("Left lobby %s"), *LobbyId);
	Lobby = {};
	Names.Reset();
	switch (Reason)
	{
	case EBeaconBoxLobbyLeftReason::Kicked:
		Tell(LOCTEXT("Kicked", "THE OWNER REMOVED YOU FROM THE LOBBY"));
		break;
	case EBeaconBoxLobbyLeftReason::Idle:
		Tell(LOCTEXT("Idle", "THE LOBBY CLOSED: NOTHING HAPPENED FOR A LONG TIME"));
		break;
	default:
		Tell(FText());
		break;
	}
	OnChanged.Broadcast();
}

void ULobby::SetSetting(const FString& Key, const FString& Value)
{
	if (IsOwner())
	{
		UBeaconBoxSubsystem::Get()->SetLobbySettings({ { Key, Value } }, {}, 0, Report());
	}
}

void ULobby::SetValue(const FString& Key, const FString& Value)
{
	const FBeaconBoxLobbyMember* Mine = Me();
	TMap<FString, FString> Values = Mine != nullptr ? Mine->Values : TMap<FString, FString>();
	Values.Add(Key, Value);
	UBeaconBoxSubsystem::Get()->SetMemberValues(Values, Report());
}

void ULobby::Tell(const FText& Text)
{
	News = Text;
	OnChanged.Broadcast();
}

FString ULobby::NameOf(const FString& UserId) const
{
	const FString* Name = Names.Find(UserId);
	return Name != nullptr ? *Name : FString(TEXT("SOMEBODY"));
}

bool ULobby::IsRacing() const
{
	const UWorld* World = GetGameInstance()->GetWorld();
	const APlayerController* Player = World != nullptr ? World->GetFirstPlayerController() : nullptr;
	return Player != nullptr && !Player->IsA<AMenuPlayer>();
}

TDelegate<void(const FBeaconBoxResult&, const FBeaconBoxLobby&)> ULobby::Report()
{
	return FBeaconBoxLobbyRead::CreateWeakLambda(this, [this](const FBeaconBoxResult& Result, const FBeaconBoxLobby&)
	{
		if (!Result.IsOk())
		{
			Tell(FText::FromString(Result.Message.ToUpper()));
		}
	});
}

#undef LOCTEXT_NAMESPACE
