#define APCLIENT_DEBUG
#define _WEBSOCKETPP_CPP11_STL_

#define _WIN32_WINNT 0x0600

#include <apclient.hpp>

#include "DialogueEditor.h"

#include <fstream>
#include <imgui.h>
#include <tinyfiledialogs.h>
#include <backends/imgui_impl_sdl3.h>
#include <backends/imgui_impl_sdlrenderer3.h>
#include <nlohmann/json.hpp>

#include "DialogueEditorGuide.h"
#include "imgui_internal.h"
#include "../LawnApp.h"
#include "../Lawn/Widget/AwardScreen.h"
#include "../Lawn/Widget/StoreScreen.h"
#include "../SexyAppFramework/APDialogueClient.h"
#include "../SexyAppFramework/APDialogueClientInternalTypes.h"
#include "../SexyAppFramework/APWrapper.h"

struct BackgroundState
{
    ImVec2 min;
    ImVec2 max;
};

struct DialogueEditorPrivate
{
    LawnApp* mApp;
    StoreScreen* storeScreen;
    AwardScreen* awardScreen;
    std::string current_file;

    DialogueFile mDialogueFile;
    std::vector<string> availableDialogue;
    std::string selected_item;

    std::string oldSelection;
    APDialogueClient::DialogueType oldDialogType;

    std::string apHostPort;
    std::string apSlot;
    std::string apPassword;
    std::string apError;
    APClient* mAP = nullptr;
    bool deleteAP = false;

    std::string crazyDaveText;

    bool showBadFilePopup = false;
    bool showDownloadPopup = false;
    bool showArchipelagoPopup = false;
    bool showGuide = true;

    bool previewCurrentPlayer = false;

    bool focusTextField = false;

    BackgroundState playerPlaceholder;
    BackgroundState itemPlaceholder;
    BackgroundState gamePlaceholder;

    APDialogueClient::DialogueType dialogueType = APDialogueClient::DialogueType::CrazyDave;

    std::string selectedDownloadGame;
    std::optional<std::stop_source> downloadStopSource;

    void populateAvailableDialogue()
    {
        availableDialogue.clear();
        for (auto dialogue : mDialogueFile.dialogue)
        {
            availableDialogue.push_back(dialogue.first);
        }
    }

    bool loadJson(nlohmann::json& json)
    {
        try
        {
            mDialogueFile = json.get<DialogueFile>();
            populateAvailableDialogue();
            return true;
        }
        catch (...)
        {
            return false;
        }
    }

    void saveJson()
    {
        std::ofstream f(current_file);
        nlohmann::json json(mDialogueFile);
        f << std::setw(4) << json;
    }
};

void ImguiEditText(std::string* source, const char* label)
{
    static char text_buffer[128];
    strncpy(text_buffer, source->c_str(), 128);

    if (ImGui::InputText(label, text_buffer, 128))
    {
        *source = text_buffer;
    }
}

void ImGuiWithBackground(BackgroundState& state, const char* text, ImU32 col)
{
    ImGui::GetWindowDrawList()->AddRectFilled(state.min, state.max, col, 0);

    ImGui::TextWrapped(text);
    state.min = ImGui::GetItemRectMin();
    state.max = ImGui::GetItemRectMax();
}

DialogueEditor::DialogueEditor(LawnApp* theApp)
{
    d = new DialogueEditorPrivate();
    d->mApp = theApp;

    TodLoadResources("DelayLoad_Zombatar");

    d->storeScreen = new StoreScreen(theApp);
    d->storeScreen->mInert = true;

    d->awardScreen = new AwardScreen(theApp, AWARD_FORLEVEL);
    d->awardScreen->mInert = true;
    d->awardScreen->mFadeInCounter = 0;
}

DialogueEditor::~DialogueEditor()
{
    delete d;
}

void DialogueEditor::ImGuiDraw()
{
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    MenuBar();

    if (!d->availableDialogue.empty())
    {
        ImGui::Begin("Available Items", nullptr, ImGuiWindowFlags_None);

        ImGui::PushItemWidth(-1);
        ImGui::Text(d->mDialogueFile.gameName.c_str());

        if (ImGui::BeginListBox("##List", ImVec2(-1, -1)))
        {
            for (auto itemName : d->availableDialogue)
            {
                std::string status = "[";
                if (d->mDialogueFile.dialogue[itemName].crazyDave.empty())
                {
                    status += " ";
                }
                else
                {
                    status += "X";
                }
                if (d->mDialogueFile.dialogue[itemName].awardScreen.empty())
                {
                    status += " ";
                }
                else
                {
                    status += "X";
                }
                status += "] ";

                auto text = status + itemName;
                bool selected = d->selected_item == itemName;
                if (ImGui::Selectable(text.c_str(), &selected))
                {
                    d->selected_item = itemName;
                }

                if (selected)
                {
                    ImGui::SetItemDefaultFocus();
                    if (d->focusTextField)
                    {
                        ImGui::ScrollToItem(ImGuiScrollFlags_KeepVisibleCenterY);
                    }
                }
            }

            ImGui::EndListBox();
        }

        ImGui::PopItemWidth();
        ImGui::End();
    }

    if (d->mDialogueFile.dialogue.contains(d->selected_item))
    {
        ImGui::Begin("Text Editor", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::PushItemWidth(600);

        ImGui::Text(d->selected_item.c_str());

        ImGui::PushItemWidth(150);
        const char* dialogueTypes[] = {"Crazy Dave", "Award Screen"};
        int dialogueType = static_cast<int>(d->dialogueType);
        if (ImGui::Combo("##DialogueType", &dialogueType, dialogueTypes, 2))
        {
            d->dialogueType = static_cast<APDialogueClient::DialogueType>(dialogueType);
            d->focusTextField = true;
        }
        ImGui::PopItemWidth();

        auto item = &d->mDialogueFile.dialogue[d->selected_item];
        std::string* text_source = nullptr;
        switch (d->dialogueType)
        {
        case APDialogueClient::DialogueType::CrazyDave:
            text_source = &item->crazyDave;
            break;
        case APDialogueClient::DialogueType::AwardScreen:
            text_source = &item->awardScreen;
            break;
        }

        if (text_source)
        {
            static char text_buffer[128];
            strncpy(text_buffer, text_source->c_str(), 128);

            ImGui::PushItemWidth(450);
            if (d->focusTextField)
            {
                ImGui::SetKeyboardFocusHere();
                d->focusTextField = false;
            }
            ImGui::SameLine();
            if (ImGui::InputText("##Text", text_buffer, 128))
            {
                if (d->oldSelection == d->selected_item && d->oldDialogType == d->dialogueType)
                {
                    *text_source = text_buffer;
                }
                d->saveJson();
            }

            // Retain these so we don't overwrite a different string if they were changed
            d->oldSelection = d->selected_item;
            d->oldDialogType = d->dialogueType;
            ImGui::PopItemWidth();

            ImGui::Text("Remaining placeholders:");
            if (text_source->find("{{player}}") == std::string::npos)
            {
                ImGui::SameLine();
                ImGuiWithBackground(d->playerPlaceholder, "{{player}}", IM_COL32(100, 100, 100, 255));
            }
            if (text_source->find("{{item}}") == std::string::npos)
            {
                ImGui::SameLine();
                ImGuiWithBackground(d->itemPlaceholder, "{{item}}", IM_COL32(100, 100, 100, 255));
            }
            if (text_source->find("{{game}}") == std::string::npos)
            {
                ImGui::SameLine();
                ImGuiWithBackground(d->gamePlaceholder, "{{game}}", IM_COL32(100, 100, 100, 255));
            }
        }

        ImGui::PopItemWidth();
        ImGui::End();
    }

    if (d->showBadFilePopup)
    {
        ImGui::OpenPopup("Bad File");
    }

    if (ImGui::BeginPopupModal("Bad File", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("Unable to open the file. It may be in the wrong format or corrupt.");
        if (ImGui::Button("OK"))
        {
            d->showBadFilePopup = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (d->showArchipelagoPopup)
    {
        ImGui::OpenPopup("Archipelago");
    }

    auto _false = false;
    if (ImGui::BeginPopupModal("Archipelago", d->showArchipelagoPopup ? nullptr : &_false,
                               ImGuiWindowFlags_AlwaysAutoResize))
    {
        if (d->mAP)
        {
            ImGui::Text("One moment please...");
            if (ImGui::Button("Cancel"))
            {
                d->deleteAP = true;
            }
        }
        else
        {
            ImGui::TextWrapped(
                "Please create a multiworld with the game that you want to write dialogue for, and then enter the connection details for that slot below.");
            ImGui::TextWrapped(
                "The game options are not important - all items that the game can possibly send will be imported for editing.");
            ImguiEditText(&d->apHostPort, "Archipelago Host & Port");
            ImguiEditText(&d->apSlot, "Archipelago Slot");
            ImguiEditText(&d->apPassword, "Archipelago Password");
            if (!d->apError.empty())
            {
                ImGui::TextWrapped(d->apError.c_str());
            }
            if (ImGui::Button("Cancel"))
            {
                d->showArchipelagoPopup = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Download Game Information and Save"))
            {
                d->apError.clear();
                d->mAP = new APClient(GetAPUuid(), "", d->apHostPort);
                d->mAP->set_socket_connected_handler([this]
                {
                    d->mAP->ConnectSlot(d->apSlot, d->apPassword, 0, {"TextOnly"});
                });
                d->mAP->set_slot_connected_handler([this](const nlohmann::json&)
                {
                    d->mAP->GetDataPackage({d->mAP->get_player_game(d->mAP->get_player_number())});
                });
                d->mAP->set_slot_refused_handler([this](std::list<std::string> errors)
                {
                    if (std::ranges::find(errors, "InvalidSlot") != std::end(errors))
                    {
                        d->apError = "Check the slot name and try again.";
                    }
                    else
                    {
                        d->apError = "Unable to connect to Archipelago. Check your parameters and try again.";
                    }
                    d->deleteAP = true;
                });
                d->mAP->set_data_package_changed_handler([this](const nlohmann::json& json)
                {
                   auto gameName = d->mAP->get_player_game(d->mAP->get_player_number());
                   std::string newName;

                   for (auto c : gameName) {
                       if (std::isalnum(c)) {
                           newName += c;
                       }
                   }

                   const char* filterPatterns[] = {"*.json"};
                   const char* file_path = tinyfd_saveFileDialog(
                       "Save Dialogue File",
                       (newName + ".json").c_str(),
                       1,
                       filterPatterns,
                       "JSON file"
                   );

                    if (file_path)
                    {
                        d->mDialogueFile = DialogueFile();
                        d->mDialogueFile.gameName = gameName;

                        auto gameDataPackage = json["games"][gameName];
                        auto itemNameToId = gameDataPackage["item_name_to_id"];

                        for (auto& [key, value] : itemNameToId.items())
                        {
                            d->mDialogueFile.dialogue.insert_or_assign(key, Dialogue());
                        }
                        d->current_file = file_path;
                        d->saveJson();
                        d->populateAvailableDialogue();

                        d->showArchipelagoPopup = false;
                        ImGui::CloseCurrentPopup();
                    }

                    d->deleteAP = true;
                });
            }
        }
        ImGui::EndPopup();
    }

    if (d->showDownloadPopup)
    {
        ImGui::OpenPopup("Download Existing Dialogue File");
    }
    _false = false;

    if (ImGui::BeginPopupModal("Download Existing Dialogue File", d->showDownloadPopup ? nullptr : &_false,
                               ImGuiWindowFlags_None))
    {
        if (d->downloadStopSource.has_value())
        {
            ImGui::Text("One moment please...");
            if (ImGui::Button("Cancel"))
            {
                d->downloadStopSource.value().request_stop();
                d->downloadStopSource.reset();
            }
        }
        else
        {
            ImGui::TextWrapped("Which game's dialogue do you want to download?");

            ImGui::PushItemWidth(-1);

            if (ImGui::BeginListBox("##List", ImVec2(-1, ImGui::GetContentRegionAvail().y - 25)))
            {
                for (auto game : d->mApp->mAPDialogueClient->AvailableGames())
                {
                    bool selected = d->selectedDownloadGame == game;
                    if (ImGui::Selectable(game.c_str(), &selected))
                    {
                        d->selectedDownloadGame = game;
                    }

                    if (selected)
                    {
                        ImGui::SetItemDefaultFocus();
                    }
                }

                ImGui::EndListBox();
            }
            
            if (ImGui::Button("Cancel"))
            {
                d->showDownloadPopup = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            ImGui::BeginDisabled(d->selectedDownloadGame.empty());
            if (ImGui::Button("Download Game Information and Save"))
            {
                d->downloadStopSource = std::stop_source();
                d->mApp->mAPDialogueClient->DownloadDialogueFileCallback(d->selectedDownloadGame, [this](std::optional<DialogueFile> dialogueFile)
                {
                    d->downloadStopSource.reset();
                    if (dialogueFile.has_value())
                    {
                        const char* filterPatterns[] = {"*.json"};
                        const char* file_path = tinyfd_saveFileDialog(
                            "Save Dialogue File",
                            (d->selectedDownloadGame + ".json").c_str(),
                            1,
                            filterPatterns,
                            "JSON file"
                        );

                        if (file_path)
                        {
                            d->mDialogueFile = dialogueFile.value();
                            d->current_file = file_path;
                            d->saveJson();
                            d->populateAvailableDialogue();

                            d->showDownloadPopup = false;
                            ImGui::CloseCurrentPopup();
                        }
                    }
                    else
                    {
                        // TODO: problem
                    }
                }, d->downloadStopSource.value().get_token());
            }
            ImGui::EndDisabled();
        }
        ImGui::EndPopup();
    }

    DialogueEditorComponents::DialogueEditorGuide(&d->showGuide);

    if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_DownArrow,
                                 ImGuiInputFlags_RouteGlobal | ImGuiInputFlags_Repeat))
    {
        GoDown();
    }
    else if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_UpArrow,
                                      ImGuiInputFlags_RouteGlobal | ImGuiInputFlags_Repeat))
    {
        GoUp();
    }
    else if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_LeftArrow,
                                      ImGuiInputFlags_RouteGlobal | ImGuiInputFlags_RouteOverFocused |
                                      ImGuiInputFlags_RouteOverActive | ImGuiInputFlags_Repeat))
    {
        GoLeft();
    }
    else if (ImGui::IsKeyChordPressed(ImGuiMod_Alt | ImGuiKey_RightArrow,
                                      ImGuiInputFlags_RouteGlobal | ImGuiInputFlags_RouteOverFocused |
                                      ImGuiInputFlags_RouteOverActive | ImGuiInputFlags_Repeat))
    {
        GoRight();
    }
    else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Enter,
                                      ImGuiInputFlags_RouteGlobal | ImGuiInputFlags_Repeat))
    {
        GoNext();
    }
    else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, ImGuiInputFlags_RouteGlobal))
    {
        TriggerOpenAction();
    }
    else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N, ImGuiInputFlags_RouteGlobal))
    {
        d->showArchipelagoPopup = true;
    }
    else if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Q, ImGuiInputFlags_RouteGlobal))
    {
        SendMessage(d->mApp->mHWnd, WM_CLOSE, NULL, NULL);
    }

    d->previewCurrentPlayer = (ImGui::IsKeyDown(ImGuiKey_LeftAlt) || ImGui::IsKeyDown(ImGuiKey_RightAlt)) && (
        ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift));

    ImGui::Render();
}

void DialogueEditor::MenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Create File from Archipelago", "Ctrl+N"))
            {
                d->showArchipelagoPopup = true;
            }
            if (ImGui::MenuItem("Open Local File", "Ctrl+O"))
            {
                TriggerOpenAction();
            }
            if (ImGui::MenuItem("Download an existing dialogue file"))
            {
                d->showDownloadPopup = true;
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Exit", "Ctrl+Q"))
            {
                SendMessage(d->mApp->mHWnd, WM_CLOSE, NULL, NULL);
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View"))
        {
            if (ImGui::MenuItem("Crazy Dave", nullptr, d->dialogueType == APDialogueClient::DialogueType::CrazyDave))
            {
                d->dialogueType = APDialogueClient::DialogueType::CrazyDave;
            }
            if (ImGui::MenuItem("Award Screen", nullptr,
                                d->dialogueType == APDialogueClient::DialogueType::AwardScreen))
            {
                d->dialogueType = APDialogueClient::DialogueType::AwardScreen;
            }
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Go"))
        {
            if (ImGui::MenuItem("Next String", "Ctrl+Enter", false, !d->current_file.empty()))
            {
                GoNext();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Previous Item", "Alt+Up", false, !d->current_file.empty()))
            {
                GoUp();
            }
            if (ImGui::MenuItem("Next Item", "Alt+Down", false, !d->current_file.empty()))
            {
                GoDown();
            }
            if (ImGui::MenuItem("Previous Scene", "Alt+Left"))
            {
                GoLeft();
            }
            if (ImGui::MenuItem("Next Scene", "Alt+Right"))
            {
                GoRight();
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help"))
        {
            if (ImGui::MenuItem("Show Guide", nullptr, d->showGuide))
            {
                d->showGuide = !d->showGuide;
            }
            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

void DialogueEditor::Draw(Sexy::Graphics* g)
{
    Widget::Draw(g);

    switch (d->dialogueType)
    {
    case APDialogueClient::DialogueType::CrazyDave:
        d->storeScreen->Draw(g);
        break;
    case APDialogueClient::DialogueType::AwardScreen:
        d->awardScreen->Draw(g);
        break;
    }
}

void DialogueEditor::Update()
{
    Widget::Update();

    if (d->deleteAP)
    {
        delete d->mAP;
        d->mAP = nullptr;
        d->deleteAP = false;
    }
    if (d->mAP)
    {
        d->mAP->poll();
    }

    d->storeScreen->Update();

    if (d->mApp->mCrazyDaveState != CrazyDaveState::CRAZY_DAVE_ENTERING && d->mApp->mCrazyDaveState !=
        CrazyDaveState::CRAZY_DAVE_OFF)
    {
        d->awardScreen->mFakeItemName = d->selected_item;
        d->awardScreen->mFakePlayerName = d->previewCurrentPlayer ? "Your" : "Player1's";

        std::string crazyDaveText;
        if (d->mDialogueFile.dialogue.contains(d->selected_item))
        {
            auto item = d->mDialogueFile.dialogue[d->selected_item];
            if (item.crazyDave.empty())
            {
                crazyDaveText =
                    "To some, this is worthless. To others, it's worth the arbitrary price I decided upon.{NO_CLICK}";
            }
            else
            {
                crazyDaveText = item.crazyDave + "{NO_CLICK}";
                crazyDaveText = TodReplaceString(crazyDaveText, "{{player}}", "Player1");
                crazyDaveText = TodReplaceString(crazyDaveText, "{{player_you}}",
                                                 d->previewCurrentPlayer ? "you" : "Player1");
                crazyDaveText = TodReplaceString(crazyDaveText, "{{player_your}}",
                                                 d->previewCurrentPlayer ? "your" : "Player1's");
                crazyDaveText = TodReplaceString(crazyDaveText, "{{item}}", d->selected_item);
                crazyDaveText = TodReplaceString(crazyDaveText, "{{game}}", d->mDialogueFile.gameName);
            }

            if (item.awardScreen.empty())
            {
                d->awardScreen->mFakeText = "An item from a world far far away";
            }
            else
            {
                std::string awardText = item.awardScreen;
                awardText = TodReplaceString(awardText, "{{player}}", "Player1");
                awardText = TodReplaceString(awardText, "{{player_you}}", d->previewCurrentPlayer ? "you" : "Player1");
                awardText = TodReplaceString(awardText, "{{player_your}}",
                                             d->previewCurrentPlayer ? "your" : "Player1's");
                awardText = TodReplaceString(awardText, "{{item}}", d->selected_item);
                awardText = TodReplaceString(awardText, "{{game}}", d->mDialogueFile.gameName);
                d->awardScreen->mFakeText = awardText;
            }
        }
        else
        {
            crazyDaveText = "Welcome to the Dialogue Editor!{NO_CLICK}";
            d->awardScreen->mFakeText = "Welcome to the Dialogue Editor!";
            d->awardScreen->mFakeItemName = "Item";
        }
        if (crazyDaveText != d->crazyDaveText)
        {
            d->storeScreen->SetBubbleText(crazyDaveText, 1, false);
        }
    }

    this->MarkDirty();
}

void DialogueEditor::GoUp()
{
    ImGui::ClearActiveID();
    int selected_item_index = std::distance(d->availableDialogue.begin(),
                                            std::ranges::find(d->availableDialogue, d->selected_item));
    selected_item_index--;
    if (selected_item_index < d->availableDialogue.size())
    {
        d->selected_item = d->availableDialogue[selected_item_index];
        d->focusTextField = true;
    }
}

void DialogueEditor::GoDown()
{
    ImGui::ClearActiveID();
    int selected_item_index = std::distance(d->availableDialogue.begin(),
                                            std::ranges::find(d->availableDialogue, d->selected_item));
    if (selected_item_index >= d->availableDialogue.size()) selected_item_index = -1;
    selected_item_index++;
    if (selected_item_index < d->availableDialogue.size())
    {
        d->selected_item = d->availableDialogue[selected_item_index];
        d->focusTextField = true;
    }
}

void DialogueEditor::GoLeft()
{
    ImGui::ClearActiveID();
    switch (d->dialogueType)
    {
    case APDialogueClient::DialogueType::CrazyDave:
        break;
    case APDialogueClient::DialogueType::AwardScreen:
        d->dialogueType = APDialogueClient::DialogueType::CrazyDave;
        break;
    }
    d->focusTextField = true;
}

void DialogueEditor::GoRight()
{
    ImGui::ClearActiveID();
    switch (d->dialogueType)
    {
    case APDialogueClient::DialogueType::CrazyDave:
        d->dialogueType = APDialogueClient::DialogueType::AwardScreen;
        break;
    case APDialogueClient::DialogueType::AwardScreen:
        break;
    }
    d->focusTextField = true;
}

void DialogueEditor::GoNext()
{
    if (d->dialogueType == APDialogueClient::DialogueType::AwardScreen)
    {
        d->dialogueType = APDialogueClient::DialogueType::CrazyDave;
        GoDown();
    }
    else
    {
        GoRight();
    }
}

void DialogueEditor::TriggerOpenAction()
{
    const char* filterPatterns[] = {"*.json"};

    const char* file_path = tinyfd_openFileDialog(
        "Open Dialogue File",
        NULL,
        1,
        filterPatterns,
        "JSON file",
        0
    );

    if (file_path)
    {
        std::ifstream f(file_path);
        auto json = nlohmann::json::parse(f, nullptr, false);
        if (json.is_discarded())
        {
            d->showBadFilePopup = true;
        }
        else
        {
            if (d->loadJson(json))
            {
                d->current_file = file_path;
            }
            else
            {
                d->showBadFilePopup = true;
            }
        }
    }
}
