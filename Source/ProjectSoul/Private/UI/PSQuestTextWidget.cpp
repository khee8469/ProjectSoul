#include "UI/PSQuestTextWidget.h"
#include "Components/TextBlock.h"

void UPSQuestTextWidget::SetQuestText(const FText& InText)
{
	if (QuestText)
	{
		QuestText->SetText(InText);
	}
}
