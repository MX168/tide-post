#include "AnimalContacts.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
constexpr double SkinGap = .65;

bool Overlaps(const FBox& A, const FBox& B)
{
    return A.Min.X < B.Max.X && A.Max.X > B.Min.X &&
           A.Min.Y < B.Max.Y && A.Max.Y > B.Min.Y &&
           A.Min.Z < B.Max.Z && A.Max.Z > B.Min.Z;
}

// The moving centres must not cross a blocking face between two sampled frames.
FVector SweepCrossing(const FBox& From, const FBox& To, const FTideAnimalBody& Other)
{
    if (!Other.WasActive || !Other.LastBox.IsValid || Overlaps(From, Other.LastBox) ||
        !(From + To).Intersect(Other.LastBox + Other.Box)) return FVector::ZeroVector;
    const FVector Start = From.GetCenter() - Other.LastBox.GetCenter();
    const FVector End = To.GetCenter() - Other.Box.GetCenter();
    const FVector Travel = End - Start;
    const FVector Extent = From.GetExtent().ComponentMax(To.GetExtent()) +
                           Other.LastBox.GetExtent().ComponentMax(Other.Box.GetExtent());
    double Enter = 0, Leave = 1;
    int32 Face = INDEX_NONE;
    for (int32 Axis = 0; Axis < 3; ++Axis)
    {
        if (FMath::Abs(Travel[Axis]) < UE_SMALL_NUMBER)
        {
            if (FMath::Abs(Start[Axis]) >= Extent[Axis]) return FVector::ZeroVector;
            continue;
        }
        const double A = (-Extent[Axis] - Start[Axis]) / Travel[Axis];
        const double B = ( Extent[Axis] - Start[Axis]) / Travel[Axis];
        const double Near = FMath::Min(A, B);
        if (Near >= Enter) { Enter = Near; Face = Axis; }
        Leave = FMath::Min(Leave, FMath::Max(A, B));
        if (Enter > Leave) return FVector::ZeroVector;
    }
    if (Face == INDEX_NONE || Enter >= 1 || Leave <= 0 || Leave <= Enter)
        return FVector::ZeroVector;
    FVector Push = FVector::ZeroVector;
    Push[Face] = FMath::Sign(Start[Face]) * (Extent[Face] + SkinGap) - End[Face];
    return Push;
}

bool FitToSupport(const FTideAnimalBody& Body, FVector& Offset)
{
    if (!Body.Grounded || Offset.IsNearlyZero()) return true;
    if (!Body.Support && (Body.Species == TEXT("ClockSnail") || Body.Species == TEXT("Starfish")))
        return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(TideAnimalSupport), true, Body.Mesh->GetOwner());
    auto At = [&](const FVector& Point, FHitResult& Hit)
    {
        const FVector Lift(0, 0, Body.Support ? 100. : 1100.);
        const FVector Drop(0, 0, Body.Support ? 420. : 1200.);
        return Body.Support ? Body.Support->LineTraceComponent(Hit, Point + Lift, Point - Drop, Params) :
            Body.Mesh->GetWorld()->LineTraceSingleByChannel(Hit, Point + Lift, Point - Drop, ECC_GameTraceChannel1, Params);
    };
    FHitResult Before, After;
    if (!At(Body.Raw + Offset, After) || After.ImpactNormal.Z < .45) return false;
    const double StandOff = At(Body.Raw, Before) ? FMath::Clamp(Body.Raw.Z - Before.ImpactPoint.Z, -.3, 5.) : 0.;
    Offset.Z = After.ImpactPoint.Z + StandOff - Body.Raw.Z;
    return true;
}
}

void FTideAnimalContacts::Build(AActor& Owner)
{
    TInlineComponentArray<USkeletalMeshComponent*> Meshes(&Owner);
    for (USkeletalMeshComponent* Mesh : Meshes)
    {
        USkeletalMesh* Asset = Mesh->GetSkeletalMeshAsset();
        if (!Asset) continue;
        const FString Name = Asset->GetName().RightChop(3);
        if (Name == TEXT("ScarletFan") || Name == TEXT("TableCoral") || Name == TEXT("CarnationCoral")) continue;
        FTideAnimalBody& Body = Bodies.AddDefaulted_GetRef();
        Body.Mesh = Mesh;
        Body.Species = FName(*Name);
        const bool Fixed = Name == TEXT("Starfish") || Name == TEXT("ClockSnail") || Name == TEXT("BellLimpet");
        Body.Grounded = Fixed || Name.Contains(TEXT("Crab")) || Name == TEXT("SpottedReefGoby") ||
                        Name == TEXT("BlueNudibranch") || Name == TEXT("GiantReefOctopus");
        // The proof crab holds a story station above the deck.
        if (Name == TEXT("ProofCrab")) Body.Grounded = false;
        // A sea slug has a single attachment rock. A goby can make a short hop; a mobile
        // animal with access to the wider reef yields before displacing either one.
        Body.Order = Fixed ? 0 : Name == TEXT("BlueNudibranch") ? 1 : Name == TEXT("SpottedReefGoby") ? 2 :
            Name == TEXT("GiantReefOctopus") ? 3 : Body.Grounded ? 4 : Name == TEXT("MS03") ? 5 :
            Name == TEXT("BottlenoseDolphin") ? 6 : 7;
        const FBoxSphereBounds Local = Asset->GetBounds();
        Body.Shape = NewObject<UBoxComponent>(&Owner);
        Body.Shape->SetupAttachment(Mesh);
        Body.Shape->SetRelativeLocation(Local.Origin);
        FVector Envelope = FVector::OneVector;
        GConfig->GetVector(TEXT("TidePost.AnimalEnvelopes"), *Name, Envelope, GGameIni);
        // The baked loop and touch poses include the tips of the flippers, ribbons and tail.
        Body.Shape->InitBoxExtent(Local.BoxExtent * Envelope.ComponentMax(FVector::OneVector) * 1.025 + FVector(.5));
        Body.Shape->SetCanEverAffectNavigation(false);
        Body.Shape->SetGenerateOverlapEvents(false);
        Body.Shape->SetHiddenInGame(true);
        Body.Shape->SetCollisionProfileName(TEXT("TideAnimalBody"));
        Body.Shape->SetCollisionResponseToAllChannels(ECR_Ignore);
        Body.Shape->SetCollisionResponseToChannel(ECC_GameTraceChannel3,ECR_Block);
        Body.Shape->RegisterComponent();
        Owner.AddInstanceComponent(Body.Shape);
    }
    Bodies.StableSort([](const FTideAnimalBody& A, const FTideAnimalBody& B)
    {
        if (A.Order != B.Order) return A.Order < B.Order;
        return A.Shape->GetScaledBoxExtent().SizeSquared() > B.Shape->GetScaledBoxExtent().SizeSquared();
    });
    Placed.Reserve(Bodies.Num());
}

void FTideAnimalContacts::BeginRoutes()
{
    for (auto& Body : Bodies)
    {
        // Keep spline sampling independent of the corrective motion applied at the end of the last frame.
        if (!Body.Offset.IsNearlyZero() && Body.Mesh->GetComponentLocation().Equals(Body.Raw + Body.Offset, .025))
            Body.Mesh->SetWorldLocation(Body.Raw);
    }
}

void FTideAnimalContacts::Resolve(float Delta)
{
    Placed.Reset();
    LastCorrections = 0;
    const double Decay = FMath::Exp(-2.2 * FMath::Max(Delta, 0.f));
    for (int32 Index = 0; Index < Bodies.Num(); ++Index)
    {
        auto& Body = Bodies[Index];
        Body.WasActive = Body.Active;
        Body.LastBox = Body.Box;
        Body.Active = Body.Mesh->IsVisible();
        if (Body.WasActive != Body.Active || !Body.LastBox.IsValid)
            Body.Shape->SetCollisionEnabled(Body.Active ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        if (!Body.Active) { Body.Offset = FVector::ZeroVector; Body.Box.Init(); continue; }
        Body.Raw = Body.Mesh->GetComponentLocation();
        const FBox Raw = Body.Shape->Bounds.GetBox();
        FVector Offset = Body.WasActive ? Body.Offset * Decay : FVector::ZeroVector;
        if (Offset.SizeSquared() < .004) Offset = FVector::ZeroVector;
        if (Body.Grounded && !FitToSupport(Body, Offset)) Offset = FVector::ZeroVector;
        auto Free = [&](const FBox& Box)
        {
            for (const int32 Other : Placed)
                if (Overlaps(Box, Bodies[Other].Box)) return false;
            return true;
        };
        FBox Candidate = Raw.ShiftBy(Offset);
        if (Body.WasActive && Delta > 0)
        {
            for (const int32 Other : Placed)
            {
                const FVector Push = SweepCrossing(Body.LastBox, Candidate, Bodies[Other]);
                if (Push.IsNearlyZero()) continue;
                FVector Trial=Offset+Push;
                if (Body.Grounded && !FitToSupport(Body,Trial)) continue;
                Offset=Trial; Candidate=Raw.ShiftBy(Offset);
            }
        }
        if (!Free(Candidate))
        {
            // Each trial advances to an outer face and cannot re-enter an interval already cleared.
            // Keeping the shortest valid route avoids oscillation when several schools meet.
            double Best = TNumericLimits<double>::Max();
            FVector Choice = Offset;
            for (int32 Axis = 0; Axis < (Body.Grounded ? 2 : 3); ++Axis)
            for (int32 Sign : {-1, 1})
            {
                FVector Trial = Offset;
                FBox Test = Candidate;
                for (int32 Pass = 0; Pass <= Placed.Num(); ++Pass)
                {
                    double Step = 0;
                    for (const int32 Other : Placed)
                    {
                        const FBox& Block = Bodies[Other].Box;
                        if (!Overlaps(Test, Block)) continue;
                        const double Distance = Sign > 0 ? Block.Max[Axis] - Test.Min[Axis] : Test.Max[Axis] - Block.Min[Axis];
                        Step = FMath::Max(Step, Distance + SkinGap);
                    }
                    if (Step <= 0) break;
                    Trial[Axis] += Step * Sign;
                    Test = Raw.ShiftBy(Trial);
                }
                if (!FitToSupport(Body, Trial) || !Free(Raw.ShiftBy(Trial))) continue;
                const double Cost = Trial.SizeSquared() + .20 * FVector::DistSquared(Trial, Body.Offset);
                if (Cost < Best) { Choice = Trial; Best = Cost; }
            }
            if (Body.Grounded && Body.LastBox.IsValid && Best==TNumericLimits<double>::Max())
            {
                FVector Rest=Body.LastBox.GetCenter()-Raw.GetCenter();
                if (FitToSupport(Body,Rest) && Free(Raw.ShiftBy(Rest))) { Choice=Rest;Best=Rest.SizeSquared(); }
            }
            if (Best==TNumericLimits<double>::Max() && Body.Grounded)
            {
                // At the edge of a stepped reef the four axial escapes may all miss their support.
                // Walk concentric arcs on actual terrain until a legal landing can be reached.
                const double Stride=FMath::Clamp(Raw.GetExtent().Size2D()*.43,4.,24.);
                for (int32 Ring=1; Ring<=100 && Best==TNumericLimits<double>::Max(); ++Ring)
                {
                    for (int32 Bearing=0; Bearing<16; ++Bearing)
                    {
                        const double Angle=(Bearing+.37)*2.*UE_PI/16.;
                        const double Radius=Stride*(Ring<=16 ? Ring : 16. + (Ring-16)*2.5);
                        FVector Trial(Radius*FMath::Cos(Angle),Radius*FMath::Sin(Angle),0);
                        if (!FitToSupport(Body,Trial) || !Free(Raw.ShiftBy(Trial))) continue;
                        const double Cost=Trial.SizeSquared()+.20*FVector::DistSquared(Trial,Body.Offset);
                        if (Cost<Best) { Best=Cost;Choice=Trial; }
                    }
                }
            }
            Offset = Choice;
        }
        Body.Offset = Offset;
        if (!Offset.IsNearlyZero()) { Body.Mesh->SetWorldLocation(Body.Raw + Offset); ++LastCorrections; }
        Body.Box = Raw.ShiftBy(Offset);
        Placed.Add(Index);
    }
}
