#include "Misc/AutomationTest.h"

#include "Equipment/GDTWeaponDefinition.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GDTWeaponPatternTest
{
	bool YawsEqual(const TArray<float>& Actual, const TArray<float>& Expected)
	{
		if (Actual.Num() != Expected.Num())
		{
			return false;
		}
		for (int32 Index = 0; Index < Actual.Num(); ++Index)
		{
			if (!FMath::IsNearlyEqual(Actual[Index], Expected[Index], 0.001f))
			{
				return false;
			}
		}
		return true;
	}

	FGDTWeaponEffect MakeEffect(EGDTWeaponStat Stat, float Additive, float Multiplier = 1.f)
	{
		FGDTWeaponEffect Effect;
		Effect.Stat = Stat;
		Effect.Additive = Additive;
		Effect.Multiplier = Multiplier;
		return Effect;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTWeaponPatternTest, "GDTSurvivor.Weapon.Pattern",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTWeaponPatternTest::RunTest(const FString& Parameters)
{
	using namespace GDTWeaponPatternTest;
	TArray<float> Yaws;

	UGDTWeaponDefinition::GetShotYaws(EGDTFireDirection::Forward, 1, 30.f, Yaws);
	TestTrue(TEXT("One shot straight ahead"), YawsEqual(Yaws, { 0.f }));

	UGDTWeaponDefinition::GetShotYaws(EGDTFireDirection::Forward, 3, 30.f, Yaws);
	TestTrue(TEXT("Three shots in a 30 degree fan"), YawsEqual(Yaws, { -15.f, 0.f, 15.f }));

	UGDTWeaponDefinition::GetShotYaws(EGDTFireDirection::Sides, 1, 0.f, Yaws);
	TestTrue(TEXT("Broadside left and right"), YawsEqual(Yaws, { -90.f, 90.f }));

	UGDTWeaponDefinition::GetShotYaws(EGDTFireDirection::Sides, 2, 10.f, Yaws);
	TestTrue(TEXT("Two shots per side"), YawsEqual(Yaws, { -95.f, -85.f, 85.f, 95.f }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGDTWeaponValuesTest, "GDTSurvivor.Weapon.Values",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FGDTWeaponValuesTest::RunTest(const FString& Parameters)
{
	using namespace GDTWeaponPatternTest;
	UGDTWeaponDefinition* Weapon = NewObject<UGDTWeaponDefinition>(GetTransientPackage());
	Weapon->ProjectileCount = 1;
	Weapon->SpreadAngle = 0.f;
	Weapon->FireInterval = 0.2f;
	Weapon->Damage = 10.f;

	TestEqual(TEXT("Count never below 1"), Weapon->GetValues({ MakeEffect(EGDTWeaponStat::ProjectileCount, -5.f) }).ProjectileCount, 1);
	TestEqual(TEXT("Count never above 16"), Weapon->GetValues({ MakeEffect(EGDTWeaponStat::ProjectileCount, 40.f) }).ProjectileCount, 16);
	TestEqual(TEXT("Count adds up"), Weapon->GetValues({ MakeEffect(EGDTWeaponStat::ProjectileCount, 1.f), MakeEffect(EGDTWeaponStat::ProjectileCount, 1.f) }).ProjectileCount, 3);
	TestEqual(TEXT("Spread never negative"), Weapon->GetValues({ MakeEffect(EGDTWeaponStat::SpreadAngle, -50.f) }).SpreadAngle, 0.f);
	TestEqual(TEXT("Interval never below 0.05"), Weapon->GetValues({ MakeEffect(EGDTWeaponStat::FireInterval, 0.f, 0.001f) }).FireInterval, 0.05f);
	TestEqual(TEXT("Damage multiplier"), Weapon->GetValues({ MakeEffect(EGDTWeaponStat::Damage, 0.f, 1.5f) }).Damage, 15.f);
	TestEqual(TEXT("No effects = base damage"), Weapon->GetValues({}).Damage, 10.f);
	return true;
}

#endif
