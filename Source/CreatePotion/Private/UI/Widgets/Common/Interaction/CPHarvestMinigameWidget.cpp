#include "UI/Widgets/Common/Interaction/CPHarvestMinigameWidget.h"

void UCPHarvestMinigameWidget::UpdateView(const FCPHarvestSessionView& View)
{
    CurrentView = View;
    ReceiveView(CurrentView);
}