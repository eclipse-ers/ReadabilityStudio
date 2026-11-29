/********************************************************************************
 * Copyright (c) 2005-2026 Blake Madden
 *
 * This program and the accompanying materials are made available under the
 * terms of the Eclipse Public License 2.0 which is available at
 * https://www.eclipse.org/legal/epl-2.0.
 *
 * SPDX-License-Identifier: EPL-2.0
 *
 * Contributors:
 *   Blake Madden - initial implementation
 ********************************************************************************/

#include "base_project_doc.h"
#include <tuple>

//-------------------------------------------
bool BaseProjectDoc::ProjectSnapshotCommand::Do()
    {
    if (!m_applied)
        {
        m_applied = true;
        return true;
        }
    return m_doc->ApplySnapshot(m_after, m_refreshNeeded);
    }

//-------------------------------------------
bool BaseProjectDoc::ProjectSnapshotCommand::Undo()
    {
    return m_doc->ApplySnapshot(m_before, m_refreshNeeded);
    }

//-------------------------------------------
BaseProjectDoc::UndoScope::UndoScope(BaseProjectDoc* doc, wxString name)
    : m_doc(doc), m_name(std::move(name))
    {
    // changes made before the scope are their own step
    if (m_doc->m_undoScopeDepth == 0 && m_doc->m_undoStepPending)
        {
        m_doc->RecordUndoStep(_(L"Edit"));
        }
    ++m_doc->m_undoScopeDepth;
    }

//-------------------------------------------
BaseProjectDoc::UndoScope::~UndoScope()
    {
    if (--m_doc->m_undoScopeDepth == 0)
        {
        m_doc->RecordUndoStep(m_name);
        }
    }

//-------------------------------------------
void BaseProjectDoc::Modify(bool mod)
    {
    wxDocument::Modify(mod);
    if (mod && m_lastSnapshot != nullptr && !m_restoringSnapshot && m_undoScopeDepth == 0 &&
        !m_undoStepPending)
        {
        m_undoStepPending = true;
        CallAfter(
            [this]()
            {
                if (m_undoStepPending)
                    {
                    RecordUndoStep(_(L"Edit"));
                    }
            });
        }
    }

//-------------------------------------------
wxCommandProcessor* BaseProjectDoc::OnCreateCommandProcessor()
    {
    return new wxCommandProcessor{ MAX_UNDO_COUNT };
    }

//-------------------------------------------
std::shared_ptr<const BaseProjectDoc::ProjectSnapshot> BaseProjectDoc::TakeSnapshot() const
    {
    auto snapshot = std::make_shared<ProjectSnapshot>();
    snapshot->m_settings = FormatProjectSettings();
    if (GetDocumentStorageMethod() == TextStorage::EmbedText)
        {
        snapshot->m_embeddedTexts.reserve(GetEmbeddedTextCount());
        for (size_t i = 0; i < GetEmbeddedTextCount(); ++i)
            {
            const auto& text{ GetEmbeddedText(i) };
            snapshot->m_embeddedTexts.push_back((m_lastSnapshot != nullptr &&
                                                 i < m_lastSnapshot->m_embeddedTexts.size() &&
                                                 *m_lastSnapshot->m_embeddedTexts[i] == text) ?
                                                    m_lastSnapshot->m_embeddedTexts[i] :
                                                    std::make_shared<const std::wstring>(text));
            }
        }
    return snapshot;
    }

//-------------------------------------------
void BaseProjectDoc::StartUndoHistory()
    {
    std::ignore = TakeRefreshSinceUndoStep();
    m_undoStepPending = false;
    m_undoStartModified = IsModified();
    try
        {
        m_lastSnapshot = TakeSnapshot();
        }
    catch (const std::exception& exc)
        {
        m_lastSnapshot.reset();
        wxLogWarning(L"Unable to start the undo history: %s", wxString::FromUTF8(exc.what()));
        }
    }

//-------------------------------------------
void BaseProjectDoc::RecordUndoStep(const wxString& name)
    {
    if (m_lastSnapshot == nullptr || m_restoringSnapshot || m_undoScopeDepth > 0)
        {
        return;
        }
    m_undoStepPending = false;
    const auto refreshNeeded{ TakeRefreshSinceUndoStep() };

    std::shared_ptr<const ProjectSnapshot> after;
    try
        {
        after = TakeSnapshot();
        }
    catch (const std::exception& exc)
        {
        wxLogWarning(L"Unable to record the change for undo: %s", wxString::FromUTF8(exc.what()));
        return;
        }
    if (after == nullptr || *after == *m_lastSnapshot)
        {
        return;
        }

    auto* processor = GetCommandProcessor();
    if (processor != nullptr)
        {
        processor->Submit(
            new ProjectSnapshotCommand{ this, name, m_lastSnapshot, after, refreshNeeded });
        m_lastSnapshot = std::move(after);
        }
    }

//-------------------------------------------
void BaseProjectDoc::MarkUndoHistorySaved()
    {
    if (m_undoStepPending)
        {
        RecordUndoStep(_(L"Edit"));
        }
    m_undoStartModified = false;
    if (auto* processor = GetCommandProcessor(); processor != nullptr)
        {
        processor->MarkAsSaved();
        }
    }

//-------------------------------------------
bool BaseProjectDoc::ApplySnapshot(const std::shared_ptr<const ProjectSnapshot>& snapshot,
                                   const RefreshRequirement refreshNeeded)
    {
    if (snapshot == nullptr || m_restoringSnapshot || IsProcessing())
        {
        return false;
        }

    m_restoringSnapshot = true;
    const bool restored{ RestoreSnapshot(*snapshot, refreshNeeded) };
    m_restoringSnapshot = false;
    // the refreshes that the restore requested aren't part of the next edit
    std::ignore = TakeRefreshSinceUndoStep();
    if (!restored)
        {
        return false;
        }

    m_lastSnapshot = snapshot;
    // the command processor moves its position after this returns
    CallAfter([this]() { SyncModifiedWithUndoHistory(); });
    return true;
    }

//-------------------------------------------
void BaseProjectDoc::SyncModifiedWithUndoHistory()
    {
    const auto* processor = GetCommandProcessor();
    wxDocument::Modify(!GetDocumentSaved() || m_undoStartModified ||
                       (processor != nullptr && processor->IsDirty()));
    }
