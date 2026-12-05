# 南栖号邮务舱 · 九格分信柜

直接打开 **SortingCase_Dressed.glb** 可以查看整柜和七份归档邮件。**SortingCase_Dressed.blend** 保留材质、单独的信件实例和十五个 UCX 碰撞体，贴图已内嵌。用于关卡安装的静态资产分为柜体、麻绳信束和油布公文封三个网格。

| 文件 | 用途 |
| --- | --- |
| SortingCase.blend、SM_NQ_SortingCase.fbx | 柜体、分隔板、黄铜件、中文分类签和简化碰撞。前开口、每格和柜背可独立触碰。 |
| MailPacket.png、MailPacket.glb | 麻绳信束的图像参考和 Tripo 原始网格，场景使用四处。 |
| DispatchFolio.png、DispatchFolio.glb | 红褐布带、油布折封与路单的参考和 Tripo 原始网格，场景使用三处。 |
| Prepared/ | 两种邮件调平、归一化后的 FBX、底色、法线和 ORM。 |
| OakScan.png、T_MailOak_*、T_MailLabels_BC.png | 柜体顺纹木底色、微表面、粗糙度和分类签图集。 |
| provenance.json、*_prompt.txt | 两项建模任务的来源及图像生成提示。 |
| in_engine.json、exchange_validation.json | UE 内的 LOD、碰撞、布置与导出文件复读尺寸。 |

柜体宽 84.4 cm、高约 64 cm，底部中央为枢轴。从导出的 GLB 回读，含前缘细部的总深度为 29.4 cm。归档邮件底部对齐实际层板，场景中高 3.0 至 4.8 cm。Blender 文件以厘米为工作单位，GLB 按米交付。

工程用 Tools/mailroom_surfaces.py 生成表面贴图，Tools/model_sorting_case.py 生成柜体，Tools/prepare_tripo.py 处理图生网格，Tools/fit_mailroom.py 在虚幻编辑器内完成装配。桌上的航海日志和货舱家书维持各自的调查与拿取交互。
