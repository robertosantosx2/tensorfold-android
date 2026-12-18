# MiniCPM5 model architecture admission for the pinned TensorFold engine

Date: 2026-12-18  
TensorFold pin: `b92329e6f02f66e12c71bcb8ae7a5312737b8679`.

## Findings

The app's bundled MiniCPM5-15B model manifest points to `ThinkOff/MiniCPM5-15B-A2.5B-NVFP4-experts`, revision `957bde59a6bcebacba1c597597d8c6dffd5dc9d1`. Hugging Face repository metadata identifies the converted artifact's architecture as `minicpm5_moe`; the official OpenBMB base repository identifies the same architecture and model class `MiniCPM5MoEForCausalLM`.

The pinned TensorFold parser in `engines/vulkan_tf/src/config_json.zig` does not recognize `minicpm5_moe`. Its unknown-model-type path returns `UnsupportedModelType`. The app's previous `engineReady=true` entry was therefore not evidence of a runnable model.

The model is now kept out of the normal runnable catalog until TensorFold has an explicit parser, checkpoint mapping and operator implementation for this architecture.

## Contrast: MiniCPM5-2B

The separate MiniCPM5-2B manifest uses a model whose published `config.json` declares `model_type: llama` and `architectures: [LlamaForCausalLM]`. The pinned TensorFold parser has a Llama/dense-attention path, so this is a materially different compatibility case. Parser recognition alone is not a full pass: exact tensor inventory, tokenizer/template, quantization and model parity still need independent validation.

## Evidence references

- [ThinkOff converted NVFP4 checkpoint](https://huggingface.co/ThinkOff/MiniCPM5-15B-A2.5B-NVFP4-experts)
- [OpenBMB MiniCPM5-15B-A2.5B](https://huggingface.co/openbmb/MiniCPM5-15B-A2.5B)
- [OpenBMB MiniCPM5-2B config.json](https://huggingface.co/openbmb/MiniCPM5-2B/blob/main/config.json)
- Pinned parser: `engines/vulkan_tf/src/config_json.zig` in TensorFold commit `b92329e6f02f66e12c71bcb8ae7a5312737b8679`.

## Non-claims

- No MiniCPM5-15B inference is demonstrated by the app or on Raphael.
- The model's NVFP4 expert files do not establish that the TensorFold engine supports its model graph.
- A supported `llama` config type for MiniCPM5-2B does not prove that model loads, fits, or performs acceptably on Raphael.
- This change does not modify the device or install an APK.
