
#include "HeroStats.h"

void UHeroStats::AddExperience(int32 Amount)
{
    if (Amount <= 0)
    {
        return;
    }

    Experience += Amount;

    if (Experience >= 100)
    {
        Level++;
        Experience -= 100;
    }
}
