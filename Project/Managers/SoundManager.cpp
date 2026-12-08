#include "SoundManager.h"
#include "../Engine/SystemFile/Convert.h"

using Microsoft::WRL::ComPtr;
SoundManager* SoundManager::GetInstance() {
	static SoundManager instance;
	return &instance;
}

void SoundManager::Initialize() {
	HRESULT result = XAudio2Create(&xAudio2_);

	result = xAudio2_->CreateMasteringVoice(&masterVoice_);

	result = MFStartup(MF_VERSION);
	assert(SUCCEEDED(result));

	sounds_.clear();
	playSoundDatas_.clear();
	soundOneTimeDatas_.clear();
	playedSoundsThisFrame_.clear();

	//SoundData soundData = SoundLoadWave("Resource/Alarm01.wav");
	soundNum_ = 0;

	// 生成直後のエンジンは動いている.
	isPaused_ = false;
}

void SoundManager::Update() {
	// 新しいフレームなので、同じ効果音をまた鳴らせるようにする.
	playedSoundsThisFrame_.clear();
	DeleteDatas();
}

void SoundManager::DeleteDatas() {
	std::vector<std::string> deleteHandles;
	std::vector<uint32_t> deleteNums;

	for (auto it = playSoundDatas_.begin(); it != playSoundDatas_.end(); ) {
		if (IsFinishedSound(it->first)) {
			if (!it->second->canLoop) {
				deleteHandles.push_back(it->first);
			}
		}

		++it;
		continue;
	}

	//for (std::pair<std::string, PlaySoundData*> data : playSoundDatas_) {
	//	if (IsFinishedSound(data.first)) {
	//		if (!data.second->canLoop) {
	//			deleteHandles.push_back(data.first);
	//		}
	//	}
	//}

	for (std::string& deleteHandle : deleteHandles) {
		SoundStop(deleteHandle);
	}

	for (auto it = soundOneTimeDatas_.begin(); it != soundOneTimeDatas_.end(); ) {
		XAUDIO2_VOICE_STATE state;
		it->second->voice->GetState(&state);
		if (state.BuffersQueued == 0) {
			deleteNums.push_back(it->first);
		}

		++it;
		continue;
	}

	//for (std::pair<uint32_t, PlaySoundData*> data : soundOneTimeDatas_) {
	//	XAUDIO2_VOICE_STATE state;
	//
	//	data.second->voice->GetState(&state);
	//
	//	if (state.BuffersQueued == 0) {
	//		deleteNums.push_back(data.first);
	//	}
	//}

	for (uint32_t& deleteNum : deleteNums) {
		DestroyPlaySoundVoice(soundOneTimeDatas_[deleteNum].get());
		soundOneTimeDatas_.erase(deleteNum);
	}
}

void SoundManager::StopAllSounds() {
	for (auto& data : playSoundDatas_) {
		DestroyPlaySoundVoice(data.second.get());
	}
	playSoundDatas_.clear();
	for (auto& data : soundOneTimeDatas_) {
		DestroyPlaySoundVoice(data.second.get());
	}
	soundOneTimeDatas_.clear();
}

void SoundManager::SetPaused(bool isPaused) {
	if (isPaused_ == isPaused || !xAudio2_) {
		return;
	}

	isPaused_ = isPaused;
	if (isPaused_) {
		// エンジンごと止めるので、全ての音が今の再生位置で止まる.
		xAudio2_->StopEngine();
	} else {
		HRESULT result = xAudio2_->StartEngine();
		assert(SUCCEEDED(result));
	}
}

void SoundManager::Finalize() {
	// XAudio2本体より先に、再生中のSourceVoiceをすべて破棄する.
	StopAllSounds();

	xAudio2_.Reset();

	for (auto i : sounds_) {
		SoundUnload(&i.second);
	}

	MFShutdown();
}

SoundData SoundManager::LoadTest(const std::string& fileName) {
	// ここで読み込み.
	ComPtr<IMFSourceReader> reader;

	// 楽だね.
	HRESULT hr = MFCreateSourceReaderFromURL(
		Convert::ConvertString(fileName).c_str(),
		nullptr,
		&reader
	);

	ComPtr<IMFMediaType> mediaType;

	MFCreateMediaType(&mediaType);

	// ここで音声ファイルをPCMにするらしい.
	mediaType->SetGUID(
		MF_MT_MAJOR_TYPE,
		MFMediaType_Audio);

	mediaType->SetGUID(
		MF_MT_SUBTYPE,
		MFAudioFormat_PCM);

	reader->SetCurrentMediaType(
		(DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM,
		nullptr,
		mediaType.Get());

	//WaveFormatを取得するらしい
	ComPtr<IMFMediaType> currentType;

	reader->GetCurrentMediaType(
		MF_SOURCE_READER_FIRST_AUDIO_STREAM,
		&currentType);

	WAVEFORMATEX* waveFormat = nullptr;

	hr = MFCreateWaveFormatExFromMFMediaType(
		currentType.Get(),
		&waveFormat,
		nullptr);

	assert(SUCCEEDED(hr));
	assert(waveFormat != nullptr);
	assert(waveFormat->nChannels > 0);
	assert(waveFormat->nSamplesPerSec > 0);
	assert(waveFormat->nBlockAlign > 0);
	assert(waveFormat->wBitsPerSample > 0);

	// 音声データの取得
	DWORD flags = 0;

	ComPtr<IMFSample> sample;

	reader->ReadSample(
		MF_SOURCE_READER_FIRST_AUDIO_STREAM,
		0,
		nullptr,
		&flags,
		nullptr,
		&sample);

	if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
		assert(false);
	}
	ComPtr<IMFMediaBuffer> buffer;
	std::vector<BYTE> pcmData;

	sample->ConvertToContiguousBuffer(&buffer);

	BYTE* audioData = nullptr;

	DWORD maxLength = 0;
	DWORD currentLength = 0;

	buffer->Lock(
		&audioData,
		&maxLength,
		&currentLength);

	pcmData.insert(
		pcmData.end(),
		audioData,
		audioData + currentLength);

	buffer->Unlock();


	while (true)
	{
		DWORD flags = 0;

		ComPtr<IMFSample> sample;

		reader->ReadSample(
			MF_SOURCE_READER_FIRST_AUDIO_STREAM,
			0,
			nullptr,
			&flags,
			nullptr,
			&sample);

		if (flags & MF_SOURCE_READERF_ENDOFSTREAM)
			break;

		if (!sample)
			continue;

		// Bufferの取得

		sample->ConvertToContiguousBuffer(&buffer);

		BYTE* audioData = nullptr;

		DWORD maxLength = 0;
		DWORD currentLength = 0;

		buffer->Lock(
			&audioData,
			&maxLength,
			&currentLength);

		pcmData.insert(
			pcmData.end(),
			audioData,
			audioData + currentLength);

		buffer->Unlock();

	}

	SoundData data;
	data.pcmData = pcmData;
	data.waveFormat = *waveFormat;

	CoTaskMemFree(waveFormat);

	return data;
}

SoundData SoundManager::RegisterSound(const std::string& name, const std::string& filePath) {
	sounds_[name] = LoadTest(filePath);

	return sounds_[name];
}

SoundData SoundManager::GetSoundData(const std::string& name) {
	auto it = sounds_.find(name);

	assert(it != sounds_.end());
	return it->second;
}

void SoundManager::SetSoundDataVolume(const std::string& name, float volume) {
	auto it = playSoundDatas_.find(name);

	assert(it != playSoundDatas_.end());
	it->second->volume = volume;
}

void SoundManager::SetSoundDataSpeed(const std::string& name, float speed) {
	auto it = playSoundDatas_.find(name);

	assert(it != playSoundDatas_.end());
	it->second->currentSpeed = speed;
}

PlaySoundData* SoundManager::GetPlaySoundData(const std::string& name) {
	auto it = playSoundDatas_.find(name);

	assert(it != playSoundDatas_.end());
	return it->second.get();
}

void SoundManager::SoundUnload(SoundData* soundData) {
}

void SoundManager::SoundPlay(const SoundData& soundData, float speed, float volume, SoundType type, bool canLoop, std::string handle) {
	auto it = playSoundDatas_.find(handle);
	if (it != playSoundDatas_.end()) {
		return;
	}

	HRESULT result;

	// 波形フォーマットをもとにSourceVoiceの作成.
	IXAudio2SourceVoice* pSourceVoice = nullptr;
	result = xAudio2_->CreateSourceVoice(&pSourceVoice, &soundData.waveFormat);
	assert(SUCCEEDED(result));

	// 再生する波形データの設定.
	XAUDIO2_BUFFER buf{};
	buf.pAudioData = soundData.pcmData.data();
	buf.AudioBytes = static_cast<UINT32>(soundData.pcmData.size());
	buf.Flags = XAUDIO2_END_OF_STREAM;

	if (canLoop) {
		buf.LoopLength = 0;
		buf.LoopBegin = 0;
		buf.LoopCount = XAUDIO2_LOOP_INFINITE;
	}
	float newVolume = volume;

	if (type == kBGM) {
		newVolume = newVolume * kBGMVolume_;
	}
	// 波形データの再生.
	result = pSourceVoice->SubmitSourceBuffer(&buf);
	result = pSourceVoice->Start();
	result = pSourceVoice->SetVolume(newVolume);

	playSoundDatas_[handle] = std::make_unique<PlaySoundData>();

	playSoundDatas_[handle]->buffer = buf;
	playSoundDatas_[handle]->voice = pSourceVoice;
	playSoundDatas_[handle]->canLoop = canLoop;
	playSoundDatas_[handle]->currentSpeed = speed;
	playSoundDatas_[handle]->volume = newVolume;
	playSoundDatas_[handle]->type_ = type;
}

void SoundManager::SoundPlay(const std::string& soundData, float speed, float volume, SoundType type, bool canLoop, std::string handle) {
	//SoundData a = SoundManager::GetInstance()->GetSoundData(soundData);
	SoundPlay(sounds_[soundData], speed, volume, type, canLoop, handle);
}

void SoundManager::SoundPlay(const SoundData& soundData, float speed, float volume, SoundType type) {
	HRESULT result;

	// 波形フォーマットをもとにSourceVoiceの作成.
	IXAudio2SourceVoice* pSourceVoice = nullptr;
	result = xAudio2_->CreateSourceVoice(&pSourceVoice, &soundData.waveFormat);
	assert(SUCCEEDED(result));

	// 再生する波形データの設定.
	XAUDIO2_BUFFER buf{};
	buf.pAudioData = soundData.pcmData.data();
	buf.AudioBytes = static_cast<UINT32>(soundData.pcmData.size());
	buf.Flags = XAUDIO2_END_OF_STREAM;

	// 波形データの再生.
	result = pSourceVoice->SubmitSourceBuffer(&buf);
	result = pSourceVoice->Start();
	result = pSourceVoice->SetVolume(volume);
	soundOneTimeDatas_[soundNum_] = std::make_unique<PlaySoundData>();
	soundOneTimeDatas_[soundNum_]->buffer = buf;
	soundOneTimeDatas_[soundNum_]->voice = pSourceVoice;
	soundOneTimeDatas_[soundNum_]->canLoop = false;
	soundOneTimeDatas_[soundNum_]->currentSpeed = speed;
	soundOneTimeDatas_[soundNum_]->volume = volume;
	soundOneTimeDatas_[soundNum_]->type_ = type;

	soundNum_++;
}

void SoundManager::SoundPlay(const std::string& soundData, float speed, float volume, SoundType type) {
	// このフレームで既に鳴らしていれば鳴らさない(同時に大量に鳴って音が割れるのを防ぐ).
	if (!playedSoundsThisFrame_.insert(soundData).second) {
		return;
	}
	//SoundData a = SoundManager::GetInstance()->GetSoundData(soundData);
	SoundPlay(sounds_[soundData], speed, volume, type);
}

void SoundManager::SoundPause(std::string handle) {
	auto it = playSoundDatas_.find(handle);
	if (it == playSoundDatas_.end()) {
		return;
	}

	GetPlaySoundData(handle)->voice->Stop();
}

void SoundManager::SoundResume(std::string handle) {
	auto it = playSoundDatas_.find(handle);
	if (it == playSoundDatas_.end()) {
		return;
	}

	GetPlaySoundData(handle)->voice->Start();
}

void SoundManager::SoundStop(std::string handle) {
	auto it = playSoundDatas_.find(handle);
	if (it == playSoundDatas_.end()) {
		return;
	}

	DestroyPlaySoundVoice(it->second.get());
	playSoundDatas_.erase(it);
}

void SoundManager::DestroyPlaySoundVoice(PlaySoundData* data) {
	if (!data || !data->voice) {
		return;
	}

	// 停止してバッファを捨ててから、SourceVoice自体を破棄する.
	// (DestroyVoiceしないとXAudio2内部のメモリが解放されずに残り続ける).
	data->voice->Stop();
	data->voice->FlushSourceBuffers();
	data->voice->DestroyVoice();
	data->voice = nullptr;
}

bool SoundManager::IsFinishedSound(std::string handle) {
	auto it = playSoundDatas_.find(handle);
	if (it == playSoundDatas_.end()) {
		return true;
	}

	XAUDIO2_VOICE_STATE state;

	GetPlaySoundData(handle)->voice->GetState(&state);

	if (state.BuffersQueued == 0) {
		return true;
	}

	return false;
}
void SoundManager::ResetBGM() {
	for (auto it = playSoundDatas_.begin(); it != playSoundDatas_.end(); )
	{
		if (it->second->type_ != SoundType::kBGM)
		{
			++it;
			continue;
		}

		// release()は所有権を手放すだけで削除しないのでメモリリークになっていた.
		// SourceVoiceを破棄してからeraseする(unique_ptrがPlaySoundDataを解放する).
		DestroyPlaySoundVoice(it->second.get());
		it = playSoundDatas_.erase(it);
	}

}

void SoundManager::SoundPlayWave(const SoundData& soundData) {

	HRESULT result;

	// 波形フォーマットをもとにSourceVoiceの作成.
	IXAudio2SourceVoice* pSourceVoice = nullptr;
	result = xAudio2_->CreateSourceVoice(&pSourceVoice, &soundData.waveFormat);
	assert(SUCCEEDED(result));

	// 再生する波形データの設定.
	XAUDIO2_BUFFER buf{};
	buf.pAudioData = soundData.pcmData.data();
	buf.AudioBytes = static_cast<UINT32>(soundData.pcmData.size());
	buf.Flags = XAUDIO2_END_OF_STREAM;

	// 波形データの再生.
	result = pSourceVoice->SubmitSourceBuffer(&buf);
	result = pSourceVoice->Start();

	// 元のデータ.
	/*
	HRESULT result;

	// 波形フォーマットをもとにSourceVoiceの作成.
	IXAudio2SourceVoice* pSourceVoice = nullptr;
	result = xAudio2->CreateSourceVoice(&pSourceVoice, &soundData.wfex);
	assert(SUCCEEDED(result));

	// 再生する波形データの設定.
	XAUDIO2_BUFFER buf{};
	buf.pAudioData = soundData.pBuffer;
	buf.AudioBytes = soundData.bufferSize;
	buf.Flags = XAUDIO2_END_OF_STREAM;

	// 波形データの再生.
	result = pSourceVoice->SubmitSourceBuffer(&buf);
	result = pSourceVoice->Start();
	*/
}
