# M8f AMD model-attached effect census

This extends the4400 BED/EPL/EP/PB root census. Full shallow re-extraction of4679 inventory AMD roots(4118 distinct root SHA-256) found1081 EFFECT_* members/578 distinct member identities, in531.72 seconds with zero exceptions. A second pass inspected all245 core adjunct3 AMD spans(129 distinct models), adding40 logical members and7 new identities. Combined: **1121 logical member spans,585 distinct payload SHA-256**. These are model-attached dependencies, not1121 additional root assets or proven legal battle triggers.

| Domain | EPL2E0 | EPL2E2 | TRACK2E3 | ADDMOT2E4 | EDGE2E5 | Total |
|---|---:|---:|---:|---:|---:|---:|
| standalone-AMD | 236 | 197 | 517 | 109 | 22 | 1081 |
| core-model-adjunct-AMD | 1 | 0 | 18 | 0 | 21 | 40 |
| Distinct payload identities |92|118|277|71|27|585|

## Per-CPK counts and selected-set hashes

All inventory CPKs are represented; movie/sysdat have zero recognized member spans in this scan. Digest rows are the compact JSON arrays[domain,rootPath,rootOffset,AMD-SHA,name,type,memberOffset,size,payloadSHA], sorted lexicographically and each followed by LF. Full rows below make this digest independently reproducible. Whole CPK/immediate-parent archive identities are pinned by [root census](m8f-census.md) and the M8c census at48afcdf5204d388e021dd1f786ab7fef39afb126.

| CPK | EPL2E0 | EPL2E2 | TRACK2E3 | ADDMOT2E4 | EDGE2E5 | Selected-set SHA-256 |
|---|---:|---:|---:|---:|---:|---|
| data.cpk | 237 | 197 | 519 | 109 | 27 | `74cf61c24b06eae5ad87e06f9178d92c92f85d1ad155845cd301b224837671d9` |
| data_c.cpk | 0 | 0 | 2 | 0 | 2 | `18b0807740c0e6d336184780c1e82e56b835f30952325f4e9e305a443328103e` |
| data_ck.cpk | 0 | 0 | 2 | 0 | 2 | `14b620bcd5b0644b0762532faaab72f174bcf99cb8b008fb146a31f04d1365fe` |
| data_de.cpk | 0 | 0 | 2 | 0 | 2 | `b205e9571251b1e19245f03ff00f8771938d1c814681db63c0c275f8eff290ac` |
| data_e.cpk | 0 | 0 | 2 | 0 | 2 | `1d306f9b08a0a1375801671854e41c927c4dde053159d439419b8582dfc8dbf2` |
| data_es.cpk | 0 | 0 | 2 | 0 | 2 | `490db04ac4885e27694257559f418c97ff952a236eb7d8852902e3c0870bfcd2` |
| data_fr.cpk | 0 | 0 | 2 | 0 | 2 | `a6e831dd97da36f7c25dd49f7be7f9aabfb7e35e864f5a5592b468fe107cba7e` |
| data_it.cpk | 0 | 0 | 2 | 0 | 2 | `c075000ace714cb45e8818bb10f3db3bb75b1ca78fd3c58a2101d5cd8ab64638` |
| data_k.cpk | 0 | 0 | 2 | 0 | 2 | `43b66370ba74f20de04ad5295c927b268b5b1491b836d2c49c1e7ade0c3cfb44` |
| data_movie.cpk | 0 | 0 | 0 | 0 | 0 | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |
| sysdat.cpk | 0 | 0 | 0 | 0 | 0 | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |

## Per-immediate-parent archive counts/hashes

| Domain | Immediate parent archive | Members | Selected-set SHA-256 |
|---|---|---:|---|
| core-model-adjunct-AMD | `data.cpk` | 3 | `9cf8277d24c510e9e86467ab24915df4565ba64d934f13a3afe6de486673e841` |
| core-model-adjunct-AMD | `data.cpk::battle/boss/e215.bin` | 4 | `500f3157ce02c5015e9ebb38bd7f7f3bf5403715290be94c1d011ea6251d9d0c` |
| core-model-adjunct-AMD | `data.cpk::skill/15D.pac` | 1 | `c58236658c86f2a5da173ec965366f33ca194bbfb220b478ead1bb0adbc41c1c` |
| core-model-adjunct-AMD | `data_c.cpk::battle/boss/e215.bin` | 4 | `18b0807740c0e6d336184780c1e82e56b835f30952325f4e9e305a443328103e` |
| core-model-adjunct-AMD | `data_ck.cpk::battle/boss/e215.bin` | 4 | `14b620bcd5b0644b0762532faaab72f174bcf99cb8b008fb146a31f04d1365fe` |
| core-model-adjunct-AMD | `data_de.cpk::battle/boss/e215.bin` | 4 | `b205e9571251b1e19245f03ff00f8771938d1c814681db63c0c275f8eff290ac` |
| core-model-adjunct-AMD | `data_e.cpk::battle/boss/e215.bin` | 4 | `1d306f9b08a0a1375801671854e41c927c4dde053159d439419b8582dfc8dbf2` |
| core-model-adjunct-AMD | `data_es.cpk::battle/boss/e215.bin` | 4 | `490db04ac4885e27694257559f418c97ff952a236eb7d8852902e3c0870bfcd2` |
| core-model-adjunct-AMD | `data_fr.cpk::battle/boss/e215.bin` | 4 | `a6e831dd97da36f7c25dd49f7be7f9aabfb7e35e864f5a5592b468fe107cba7e` |
| core-model-adjunct-AMD | `data_it.cpk::battle/boss/e215.bin` | 4 | `c075000ace714cb45e8818bb10f3db3bb75b1ca78fd3c58a2101d5cd8ab64638` |
| core-model-adjunct-AMD | `data_k.cpk::battle/boss/e215.bin` | 4 | `43b66370ba74f20de04ad5295c927b268b5b1491b836d2c49c1e7ade0c3cfb44` |
| standalone-AMD | `data.cpk` | 630 | `e48ffabe4ba49fcaec3cd7c3c806826ef50f93b9dcc7abc6ff8933cca66e3722` |
| standalone-AMD | `data.cpk::field/pack/f001_001_rmd.arc` | 2 | `053a44cfa7d4837f7563e7ed0b8551df905976d059d21a781e509567ee2fb9fd` |
| standalone-AMD | `data.cpk::field/pack/f004_003.arc` | 1 | `bd73895ebe6a7cf018a6ea5abef0e9d06ea18398ab9fae01c93410f4392f41a6` |
| standalone-AMD | `data.cpk::field/pack/f006_001_rmd.arc` | 2 | `366ab4c78598b839f86e96fb305bf050ab52b12d1427bbda6407cbba64f44a60` |
| standalone-AMD | `data.cpk::field/pack/f006_002_rmd.arc` | 1 | `155e6bdd5c8b9273a1b8e7f348f96646d6a3093e54ebf61d6f6df61ccee8c18b` |
| standalone-AMD | `data.cpk::field/pack/f006_003_rmd.arc` | 1 | `f8ea19a5173e9f5b177b9c595324db4622d0a874b9e87154ea8a8babca5f1aab` |
| standalone-AMD | `data.cpk::field/pack/f006_004_rmd.arc` | 2 | `98fe42720b8db595366e6d3568071de42aa6dfbcfa8ab52895bfcbb290a36e77` |
| standalone-AMD | `data.cpk::field/pack/f006_005_rmd.arc` | 1 | `c49ecc17f8ab5f523cbc66f17839049e0031eddc142e86495ac56a66d6041c7e` |
| standalone-AMD | `data.cpk::field/pack/f006_006_rmd.arc` | 3 | `d6bfb18e39e5b4d94d651e6b26278416e830b0ce537fb0733ea1b91800622314` |
| standalone-AMD | `data.cpk::field/pack/f006_007_rmd.arc` | 1 | `2a25eb4a8e3bde27186da364cdbf0a28e4b2eeb9ce40179e33dabcf40ba61994` |
| standalone-AMD | `data.cpk::field/pack/f006_008_rmd.arc` | 1 | `2ac65565e2e089035ec4fb66367233a75c052683e0c1ea691253c00626748d35` |
| standalone-AMD | `data.cpk::field/pack/f006_009.arc` | 1 | `d8be09a7d16413e331b2d3d3c9177dcdb482432e32a01a4b756554d4341a8ee1` |
| standalone-AMD | `data.cpk::field/pack/f006_010_rmd.arc` | 1 | `4f7c524cd71720fbae18e5e22d1ba050d0e508c42eb0444269701330ef706297` |
| standalone-AMD | `data.cpk::field/pack/f006_013_rmd.arc` | 1 | `3c316c0c3352c4e20d8b1672ddf0f0c391079bd81db8510b3fb323236de19e23` |
| standalone-AMD | `data.cpk::field/pack/f006_015_rmd.arc` | 1 | `e01489e47bf8b39fcacb3cef8a7d72a82d3d956912d49e822ea91997c23346b0` |
| standalone-AMD | `data.cpk::field/pack/f006_020.arc` | 1 | `4c15fd7937155dbac5b48162b1b8d1c1b01b934c4a54c17530c19a703ee1b832` |
| standalone-AMD | `data.cpk::field/pack/f007_001_rmd.arc` | 1 | `3fe45a70e3acc75e8b4bdf4168ea9490695e4bbfda0d0813f05bf3933f4f9ef3` |
| standalone-AMD | `data.cpk::field/pack/f007_002_rmd.arc` | 2 | `6e2b605de87317fa2b3eac4cfe24fa2fc87688e01876ae3772409a01ced9947c` |
| standalone-AMD | `data.cpk::field/pack/f007_003_rmd.arc` | 3 | `8401790eb921fc9225fe9f5c2bfc90669f671ce513cca44f7635460f72334e6a` |
| standalone-AMD | `data.cpk::field/pack/f008_001_rmd.arc` | 2 | `4f43d3707434082531b1311c91f6b3ff6c516991ca4bc9108381f5bdf00c6c92` |
| standalone-AMD | `data.cpk::field/pack/f008_002_rmd.arc` | 3 | `7ab2ced2f891f04e0508ff9d08160a6a7da62faed1f5b11607b3383bc8ce7108` |
| standalone-AMD | `data.cpk::field/pack/f008_003.arc` | 1 | `02344b2db5d1cd543959324f6cb9f9f20a570b94c915423bce002310f268ea7f` |
| standalone-AMD | `data.cpk::field/pack/f008_004.arc` | 1 | `71394fda57654d4216a37bb77245d8f6ec1a4c00b243b522fd4cd959c2952ab5` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc` | 5 | `24d989a934f45d2bbc3f412584af2e2026f0b7eef89e1a845e5911688128be02` |
| standalone-AMD | `data.cpk::field/pack/f008_006.arc` | 2 | `f39cb29c3277fe3f13a104f9edf0a5297e2c12bbbe674f8f44a2469b4bce8f80` |
| standalone-AMD | `data.cpk::field/pack/f008_010_rmd.arc` | 2 | `1742a504da35c5a5a08af94d725ca8d67e15e633964dd5f887f699fafebbc6f0` |
| standalone-AMD | `data.cpk::field/pack/f008_011.arc` | 2 | `563520666d8b0e2b3ebed5b2cb6902c6920969dbaeb39de4e8a31efeba771e01` |
| standalone-AMD | `data.cpk::field/pack/f008_015.arc` | 1 | `9d8af49c923a1e50d0e53d968310635a4e57ac568bea202629fb305494ec1bbf` |
| standalone-AMD | `data.cpk::field/pack/f009_001_rmd.arc` | 1 | `2f0add15da615064e4603d5aedc617deabf908a7dd303fea5e4b7d15c254cc64` |
| standalone-AMD | `data.cpk::field/pack/f009_004_rmd.arc` | 1 | `40375c8e3146594f35d757dc98c8cea5044982fff1ee9731669cb552a18739a7` |
| standalone-AMD | `data.cpk::field/pack/f010_001_rmd.arc` | 2 | `ca83d953c4adf4506e5997454c50c2ba90f0ad1bb98411c6b74416610d42d597` |
| standalone-AMD | `data.cpk::field/pack/f012_002_rmd.arc` | 1 | `d5d39f96319f02479a6da839b843bde741010a212f45b3194f6cee2cf6a81c78` |
| standalone-AMD | `data.cpk::field/pack/f013_008_rmd.arc` | 2 | `6e083659fb5c9c7ac00c33d4b66314494a5141365450c7a59e947fb6cc45480d` |
| standalone-AMD | `data.cpk::field/pack/f015_001.arc` | 1 | `f163476435f0d3e2608d03496121a7011b40fce3f3dce6421756a7ad3fb483da` |
| standalone-AMD | `data.cpk::field/pack/f015_003.arc` | 1 | `0c1ade0a1604ac7d2bb6498b0782bbe06cf0203bb3a985430467e92c45879f98` |
| standalone-AMD | `data.cpk::field/pack/f016_004_rmd.arc` | 1 | `3cc9ab47638016e5178869485dc66c42329e695eeecd9af4e343f5883130951b` |
| standalone-AMD | `data.cpk::field/pack/f017_001_rmd.arc` | 1 | `070f5250c6ecee89058cbfeda3fcad535ec2ecba207324b8ccb1d63603c4c0d5` |
| standalone-AMD | `data.cpk::field/pack/f017_002_rmd.arc` | 1 | `e8327be621491454402c34c59a7d514e9991db668e1d7cb2a8454905f2787ff0` |
| standalone-AMD | `data.cpk::field/pack/f017_007.arc` | 1 | `ad222382551a79bfeeb1fb6866f2b402fd8aad9ff3aba7ff7613f1d4d717e6ab` |
| standalone-AMD | `data.cpk::field/pack/f018_001_rmd.arc` | 2 | `06cd2ec337c5508ddece0d6b3726cd2ce3aab43760c04442070df9b2c897b2c4` |
| standalone-AMD | `data.cpk::field/pack/f018_003_rmd.arc` | 1 | `ddbd216e9e80cf0ce6fecbf3ac2b7b27e68cda1e4e518eb26d35fc0c5881d1a6` |
| standalone-AMD | `data.cpk::field/pack/f018_004_rmd.arc` | 1 | `63a4fab5f2cae2f5b0ebde915b25cf727cbdbc6f1a40e56cf171c43ea37bbaa6` |
| standalone-AMD | `data.cpk::field/pack/f020_001.arc` | 1 | `20497be9d73e2622df7c21563331e3b8fa82196fe0c56577c6f65907d21fb0ed` |
| standalone-AMD | `data.cpk::field/pack/f021_001.arc` | 1 | `11b8553ed15e3e9ef78d4b3e6c4cbb7e1e2d0d19494e54b34890eaf7c26861aa` |
| standalone-AMD | `data.cpk::field/pack/f021_001_rmd.arc` | 2 | `2c8f14e5ed730bc7b31736c8a0576c0cf989ff95c7b56f353c43e3edae09186d` |
| standalone-AMD | `data.cpk::field/pack/f024_001.arc` | 1 | `b2c39629a28ffd9b5919ba246a260643ba492415f6e9870b57fdb1253e2bb109` |
| standalone-AMD | `data.cpk::field/pack/f024_002.arc` | 1 | `30691cedf1ed5f26ab2762d00b97fb5b7a7e2b5a6f43d3ecd2a6cdec2a9f13ef` |
| standalone-AMD | `data.cpk::field/pack/f025_001.arc` | 1 | `74dbf3b12657c364f48549ae668d0065059c37384facf9129643d08bdd9a76fe` |
| standalone-AMD | `data.cpk::field/pack/f030_002.arc` | 2 | `02fcf112e94687fd1ac9629d07275ec79fab12f44b315d7aeb7412989f9f02d2` |
| standalone-AMD | `data.cpk::field/pack/f031_001.arc` | 1 | `9208130b3b6335947bcb1d492a78efec74e57e300691c73eb121832511dc4561` |
| standalone-AMD | `data.cpk::field/pack/f031_002.arc` | 2 | `4ed475371fe17999ecfb75bb42bd26249cc39d6a6d6ea7ccfd54aae184a9d469` |
| standalone-AMD | `data.cpk::field/pack/f048_000.arc` | 2 | `e9f807068d723db41596a5163d3020081bde611f790b73dbaa70833384dbdeb7` |
| standalone-AMD | `data.cpk::field/pack/f048_001.arc` | 1 | `71daf2fa3b25b0c0ccd8d2b33e2712a0f13a4fc5b0ad4e294b7a3385f90f438b` |
| standalone-AMD | `data.cpk::field/pack/f100_002.arc` | 1 | `c089f2f40c6d932b78f6534acfcb683d91d96bd01d698461bdab088e548c8f3e` |
| standalone-AMD | `data.cpk::field/pack/f100_003.arc` | 2 | `a9b53155b0ccbe2984345e7559506189f7a2ac2bb820d16b9f3d6be1075e4298` |
| standalone-AMD | `data.cpk::field/pack/f222_001.arc` | 1 | `4f21a99fa93d584b2a60beca0213297cf3caf273d4a552489da0809104079534` |
| standalone-AMD | `data.cpk::field/pack/f222_002.arc` | 1 | `0cf54615cfa7f09fba87e9cfe95e8603579b9b0957c2e0582273a14c1003aabb` |
| standalone-AMD | `data.cpk::field/pack/f222_003.arc` | 1 | `22a636dbf30b873d341b730cba902097b4a44643df164611493683c65730499f` |
| standalone-AMD | `data.cpk::field/pack/f240_001_rmd.arc` | 1 | `62af8724304f2eaf5c4943f37e600e49c891f01ddc63a218da51c73f51b9c591` |
| standalone-AMD | `data.cpk::field/pack/f240_002.arc` | 1 | `ffcf6532e48429a13e8fa213441299e8582b9433961e837b6494387d86f531ce` |
| standalone-AMD | `data.cpk::field/pack/f240_003.arc` | 1 | `93d1c9cd19bb81592902981b341af22ab0c6830140452bb73dc4fd0e9ce5f0c5` |
| standalone-AMD | `data.cpk::field/pack/f241_001.arc` | 1 | `c99e614516f8dae41d168d8188884599ad584c4bcfff5927d0d36c6b71b0d329` |
| standalone-AMD | `data.cpk::field/pack/f241_002.arc` | 1 | `48312882e11797d4cf1b5004ba8ea2fbc95fa115195c58f9765a0ef312292170` |
| standalone-AMD | `data.cpk::field/pack/f242_001.arc` | 1 | `8d955c1bfb0bbd68f6c165436e5e08c76aa8e6c274b538ba2915dc5a8c0d559a` |
| standalone-AMD | `data.cpk::field/pack/f242_002.arc` | 1 | `36a623095928b320e6b7b37269bf9238f61db6d658aac3bdff3b26af8eb2d3c3` |
| standalone-AMD | `data.cpk::field/pack/f242_003.arc` | 1 | `931b466117f1027f568b416770bfa24c77e0294c6fef0a957553a8b797f1593a` |
| standalone-AMD | `data.cpk::field/pack/f244_001.arc` | 1 | `68d0555477ef365a84c3c7f29e8d2374194b19f73b0175843e9adb520ff8a4ac` |
| standalone-AMD | `data.cpk::field/pack/f244_003.arc` | 1 | `cb8c2caae2d6d05393ac5b31bbe7062ee39541064c87061677841860403c973f` |
| standalone-AMD | `data.cpk::field/pack/f245_001.arc` | 1 | `2ac594ddc63672dddc003074eb599e0acd47f0217b0f33c11bc5e21f4a512b29` |
| standalone-AMD | `data.cpk::field/pack/f245_002.arc` | 1 | `b2081876e75c58c3dfeadf95141d91cb5677b83dca41398687524367a2217d7b` |
| standalone-AMD | `data.cpk::field/pack/f246_001.arc` | 1 | `f4962ca08c227c008c3873a013419b86bbacd37fab5a3b3284f10b7755595ab4` |
| standalone-AMD | `data.cpk::field/pack/f248_001.arc` | 1 | `82c363b298a6bbddd4f4bdd9a4322d67741485722046ff61dfdd02979f5e1477` |
| standalone-AMD | `data.cpk::field/pack/object.arc` | 2 | `801eee0de01cd60f264fffdcd34c36aebde0793dd7154a3a190895729e3eb7fb` |
| standalone-AMD | `data.cpk::model/pack/bc001_c12.pac` | 1 | `b53b1b85dfbcc0d987cbfe55b35b15ad8ea3c8b64fdd0f7da8d535df4e1430f8` |
| standalone-AMD | `data.cpk::model/pack/bc001_c17.pac` | 1 | `93ec5a70e118a00e69364cb34a45a1dcbf5277fa833e1e25e4d7b49e07d56659` |
| standalone-AMD | `data.cpk::model/pack/em003.pac` | 3 | `fdb209b8944e8f646da6e866a19d4314579a406b5e5128a99374ee30dba7dc45` |
| standalone-AMD | `data.cpk::model/pack/em00A.pac` | 1 | `b1e3a3994dc97436d958540cd9cd6169c10105d2e5e3585236737d1b8a58f07e` |
| standalone-AMD | `data.cpk::model/pack/em017.pac` | 3 | `1f958f480b7f3b776344c465d2937614a8decd53803a3e2c5b44f995e38d71fe` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac` | 2 | `13bff0f34233fd60cc808feb19ab3334f84070c2d3c636bd4025665487067a9d` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac` | 2 | `02f267a27ea5698ddcc55045cee01ff3964dc74fabf1f66dd5ff24380cf983fc` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac` | 2 | `bab1d7246bbfb0adc2e2770eec357a114d0117687c4a4a4521ad0e5bba37bcf9` |
| standalone-AMD | `data.cpk::model/pack/em020.pac` | 2 | `3ea9e206adaedfeb13034363eace58494a94247cb4641f1f7a35cce8a39aa1d9` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac` | 3 | `4230968a58d511e80759f3fdfabf5b95fdfcbdda5875e2cc69fbcd431f789c9a` |
| standalone-AMD | `data.cpk::model/pack/em032.pac` | 2 | `e811d1c1acb0dee83743f7453a6b913e43e645ea5c09e61fc0e1f09bd8fb53b3` |
| standalone-AMD | `data.cpk::model/pack/em033.pac` | 2 | `241d2d0c9ef3a9131afb8d25b15213f171e7ef4b42939af2307d3670846205f9` |
| standalone-AMD | `data.cpk::model/pack/em034.pac` | 2 | `ba8d92d17770be556ad4e74a57a171b63c6e870eb1f08f4febfd87565d42ef31` |
| standalone-AMD | `data.cpk::model/pack/em035.pac` | 2 | `6d3ebf16b820a0ef3a82a8690205053a70971b5d82a6b5352743ce217fb7100b` |
| standalone-AMD | `data.cpk::model/pack/em040.pac` | 3 | `a94ac6ba614abb6a1e87f80270a87e03b361c8bda959d0cb85e8659628da7c2b` |
| standalone-AMD | `data.cpk::model/pack/em047.pac` | 2 | `f1a878b8b89461ba6b5bf709b14567c86b3f6cc28faf8b64a870ef085ba80d06` |
| standalone-AMD | `data.cpk::model/pack/em048.pac` | 2 | `1625a53601539c24b52554882df4a8441a5be5b2b0854e2afb941e6a6e7d3341` |
| standalone-AMD | `data.cpk::model/pack/em049.pac` | 2 | `51e0bd023ff070cb13b13f2978c185f39d5eedd6facfe3e7075335c4aa927875` |
| standalone-AMD | `data.cpk::model/pack/em04A.pac` | 2 | `d9d831e5f5cfd3f047f6056397153c1c7225830858ed1c5a5f46511b55ce15b5` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac` | 9 | `a7b09ab7b266ab29084e16b20684b61a2353906a528b2afe9be36bf7b5f9b24d` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac` | 9 | `a8f1941afc3cf94970ddaf707f3be3572dd76d6f1d009166f8d9ffc82082259c` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac` | 9 | `f86b3a0cdd5fb384b4b5f1ec90c8a06a07fe198961700435aa35d5cef9ed9e62` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac` | 9 | `2afb67e91752bc478d2148335c8a3bbdc398fff6f9b275135e4a02666346d3e2` |
| standalone-AMD | `data.cpk::model/pack/em055.pac` | 3 | `f2650b6f57b95b604702b639ef8180a1ca9c949e10eba5d1da3c0bd37dae9cdb` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac` | 14 | `5514c69236f98cdcbfb24ee8fe179691f9d1eeefe5c417fd1df22abedd30f328` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac` | 14 | `4d83e56cdb8f20e90f591fd4aac0f9f132bfa62b18f41bd3c7663974fc1f16b9` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac` | 14 | `85a6bce50c6fa9fb41bce983cfa2afe925ba0b45e8535a0ae417da0866000a5e` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac` | 14 | `ade9f235d20d45c6ad95074029331c9362998bcd8a20183d80e46fb8ef513288` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac` | 14 | `775dfb43c36fd444167d01f8333dfdbeca9c405b3aa606d1737855b76e68f189` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac` | 3 | `e8c96a9886a7a3a02391cc8fde160a2a690cf468dd3800092ebf9f43f9cbdfaf` |
| standalone-AMD | `data.cpk::model/pack/em06C.pac` | 1 | `9dcc8ed51a10b8ce6b15632f06655280d4ed4f4c7a25bdbe136563fb703875a9` |
| standalone-AMD | `data.cpk::model/pack/em06D.pac` | 1 | `cf928fc53c31a4bd590d4dacf826a803bbbb64dde0e20a790160f68e4a866f25` |
| standalone-AMD | `data.cpk::model/pack/em06E.pac` | 1 | `63252da42cb3d305fcde837659c1799290269d7190ac0c05a453c4423a0ae169` |
| standalone-AMD | `data.cpk::model/pack/em06F.pac` | 1 | `dd99bdbbfdbe3f77176abf2534d8996011363c7120ab2097abf53550b477e6f5` |
| standalone-AMD | `data.cpk::model/pack/em080.pac` | 3 | `7eaf6d6f97f81988e12f3766226e139d947442b83cde257afb5bbcd8fac22495` |
| standalone-AMD | `data.cpk::model/pack/em084.pac` | 1 | `eca2f531253b6adf4c2eb58bfee71065f063f86363575b7d855b39cb20c27d57` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac` | 3 | `c2081ebb68dae971149f712dd1ad5dc60ed46e7eeb5bc1e629901c066271de5f` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac` | 3 | `57c48040e770b332d1b72168069e8fbeead00b7dea04dda9cb3a3b84f5bb7c89` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac` | 3 | `98886cbd94aca7a84e527ff307c39d018832be93286695f7011112688a7d4a04` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac` | 3 | `1e44123c9e138147a3ea72bccb96d9870e00743f65ebda038d504c90d388e843` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac` | 3 | `fa4c73a83f0f840c6610e5ed248f9316e60c774fb371affa4fd6aa36294404ea` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac` | 3 | `d5368b1296d8a85543dfc6d0e05fb0e98a9b40e1c491bb6a3f3a9b4fb1410b85` |
| standalone-AMD | `data.cpk::model/pack/em090.pac` | 3 | `dac67fe57eb74c3dd31b2979d9c341be7c8fc1f4d82b069079889080b3b2f6ae` |
| standalone-AMD | `data.cpk::model/pack/em091.pac` | 3 | `ed7addec760181459a13648d5d81c953014a07247ecd3069e6a43ac062461dcf` |
| standalone-AMD | `data.cpk::model/pack/em092.pac` | 3 | `042027bf756b58b86b44426aae85143d07155566582de0cb9611910648b72baf` |
| standalone-AMD | `data.cpk::model/pack/em096.pac` | 3 | `d5b5a55dfcdd741f6bba6a7a12a708ab79204d326ec8aaa7c8fea6fce7c91f2d` |
| standalone-AMD | `data.cpk::model/pack/em0A1.pac` | 2 | `099cff0ad5ef0dd94d8f00d7c4fe94d5bf3700c29c059f2a9a273ede28a5ff27` |
| standalone-AMD | `data.cpk::model/pack/em0A2.pac` | 2 | `3dc42d3fc9cce2b815cc9c0f2e8465ba3251b68ce859a28cb7d430310e0d0171` |
| standalone-AMD | `data.cpk::model/pack/em0A3.pac` | 2 | `520d24da0398d68f29881a58183d2460f7c0b030cdb9bd9b4177534a3931256f` |
| standalone-AMD | `data.cpk::model/pack/em0A4.pac` | 2 | `75e66ab398392098ce6dafb82212326ac6bf7a5d991bc1942736109ec3ac7d45` |
| standalone-AMD | `data.cpk::model/pack/em0A5.pac` | 2 | `bb9eb3817d948fa6d46ba5af86290621be7a77916078b814f676629f9f48e51d` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac` | 3 | `7d9aae63ff9e4fbcc9b831393b48d9eba0192c00c037fc9610d84daf2359f8b7` |
| standalone-AMD | `data.cpk::model/pack/em0AE.pac` | 1 | `49b79b9a8fccb951c44de924931cfd3f4a41d6143a6b652ae10e185e63d3bd41` |
| standalone-AMD | `data.cpk::model/pack/em0AF.pac` | 1 | `b7675da1377ab655d7f24f03097ad61888aec92e59cb45fa82d60d20679d0da6` |
| standalone-AMD | `data.cpk::model/pack/em0B0.pac` | 1 | `3b451444731c6b0bbed78f4bc1724cf2ae9c950ba463831265707cfee6158d41` |
| standalone-AMD | `data.cpk::model/pack/em0B1.pac` | 1 | `fe8a43b7401516d7ee7c00a77b62e980661b9b97c7dfb4193c47757d186e4b96` |
| standalone-AMD | `data.cpk::model/pack/em0B2.pac` | 1 | `9466dfcdba166a7ffe9cae1a86d517e76cef87e411e5df979a2fcb27e159b221` |
| standalone-AMD | `data.cpk::model/pack/em0B3.pac` | 1 | `e1233312bb7eb0a5a3e169cf61c94eaa381a1d9f603e0a541a68451816aee917` |
| standalone-AMD | `data.cpk::model/pack/em0B4.pac` | 1 | `408b2f5193862e48141873f79a7ca2e29bb6e1229de523791b8901bd470f987e` |
| standalone-AMD | `data.cpk::model/pack/em0B5.pac` | 1 | `b804391f38cc1331befb2e7554f3eb789d23014833445a117053225e23416836` |
| standalone-AMD | `data.cpk::model/pack/em0B6.pac` | 1 | `2a6223aa63e39a8eb9680ed7561c405efe28f638d7b981f0e0b8003a116a5098` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac` | 3 | `f3eac2f4ffff08900ffe38990681d62b10726497a3623a81c850402416235ef3` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac` | 3 | `87914ceab22b89db6d3d2967b12c39c84a64b24639c194e83aee60a6e75c0035` |
| standalone-AMD | `data.cpk::model/pack/em0D9.pac` | 1 | `afc8fc6224d8fa999d1ed7d4ac73fff3120e3316d3377cd48effa77e2449ad15` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac` | 3 | `ed6e476d5df0693a8371f771b310b05f2261fc7b2569269658f8489aeb2347a5` |
| standalone-AMD | `data.cpk::model/pack/em102.pac` | 1 | `aca333bc1652ca26e2882957f3da38e5b11d30744ee7fd7336776fe66947067b` |
| standalone-AMD | `data.cpk::model/pack/em105.pac` | 5 | `a8105ffa15462f9a2bef835d0668d2cf91676596abfb5eb1ec69839afeb48b65` |
| standalone-AMD | `data.cpk::model/pack/em106.pac` | 12 | `012055104fa770eb56732191f01f5e56bd95e62df127b7d204e68d805d96fee9` |
| standalone-AMD | `data.cpk::model/pack/em108.pac` | 12 | `c2469b828638b00cbf5238b94af101ace7f861726a0b13b7bd38478425eeb380` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac` | 20 | `2c531e97950f36ede9aff1122b34b9b1f23b24242f6396296c486e15414a1a43` |
| standalone-AMD | `data.cpk::model/pack/em112.pac` | 1 | `bdbd3cf390685000ebaf0bc91beeff1b2a35acc421e4c81ef1c514927bb1cfc3` |
| standalone-AMD | `data.cpk::model/pack/em113.pac` | 7 | `c8adf8989e4aa059cc7dee7f876f2cb0898dc6e152a59f0ba05d282ef2bbc9a1` |
| standalone-AMD | `data.cpk::model/pack/em115.pac` | 7 | `b264021f07ad927cb0992c2189fd2d136d5b61c77c0836c76f3bd7da4fde73e8` |
| standalone-AMD | `data.cpk::model/pack/em120.pac` | 6 | `08a34a122dc0e44ed64e3d4d8f40647554d6846a308db54338cf8d2de479ff8a` |
| standalone-AMD | `data.cpk::model/pack/em121.pac` | 6 | `301fade12688a0320fbe3d9e430f32053aa13e0fd330aaec0e78df703d45727a` |
| standalone-AMD | `data.cpk::model/pack/em122.pac` | 6 | `d88b51156708df31bf5ae39e0cbf96f021f86f5a84775cc4eef1cd3f4c9d0f0e` |
| standalone-AMD | `data.cpk::model/pack/em123.pac` | 6 | `81a47b3cfd7efd957a3266872f7d88452644c906f883582868a8d1508207de33` |
| standalone-AMD | `data.cpk::model/pack/em124.pac` | 6 | `e34c6acdbab25d1b6acdaa4e1ede48c311c2d9f273e1562570a7ea371e20354b` |
| standalone-AMD | `data.cpk::model/pack/em125.pac` | 6 | `8a61cebc9ca3b995a9e66e7567b50e616b8f92ccefb8d1d60179d4d7a9a8d4b4` |
| standalone-AMD | `data.cpk::model/pack/em126.pac` | 6 | `d8e44ab7c945054a027c67fd5d488079af870d7a04ad867b1ec818cdeacc3c6a` |
| standalone-AMD | `data.cpk::model/pack/em127.pac` | 6 | `8cf06554476065a3c408e88854fe63f45e51cb2677cfd4af67d44b4558c71efe` |
| standalone-AMD | `data.cpk::model/pack/em128.pac` | 6 | `eab7670ec7c7a501504bed5435ffea544ecafd47c4c56d107106425bdb4995a9` |
| standalone-AMD | `data.cpk::model/pack/em129.pac` | 6 | `b2af837b04b1ee171eaf45f0a540b2b30db47a9fafc0fd4c9ae82236b131bfcb` |
| standalone-AMD | `data.cpk::model/pack/em134.pac` | 3 | `381656ce7ae3d8661524f0ae2af51b9a7a988ad3a4905c486f4ffd0bbe44d08f` |
| standalone-AMD | `data.cpk::model/pack/em158.pac` | 2 | `114ed5ce282a0362e6c810aea3e0571a494c97a137e70eaa315c95e46f9b1b31` |
| standalone-AMD | `data.cpk::model/pack/em15A.pac` | 1 | `149a5f7b2c78baac2782527d487b8cc2565d0eca6b69e0cea02c7d67943a9e18` |

## Complete member occurrence/hash manifest

Offsets are hexadecimal, sizes decimal. Root offset0 means the whole named AMD asset. A nonzero root offset is the descriptor-declared AMD span within the named BED/EPL/EP root. Member offset is relative to that AMD start. The AMD hash is the bounded model span, not necessarily its enclosing effect-file hash. The manifest preserves all locale/physical descriptor copies.

| Domain | Root path | AMD root offset / SHA-256 | Family/tag | Member offset | Bytes | Member SHA-256 |
|---|---|---|---|---:|---:|---|
| core-model-adjunct-AMD | `data.cpk::battle/assist/ASSIST_P000.BED` | `0x820` / `596d8a0af781f7cc765fafc03af6d46587f1d74d5a179719c79515af350027c6` | EFFECT_EDGE /`2E5` | `0x373F8` | 32 | `91d56edc7c0b120c2fba259be834bad1db31926c021f19519706c0788decb43c` |
| core-model-adjunct-AMD | `data.cpk::battle/assist/ASSIST_P001.BED` | `0x820` / `ff49baf876bd0fe2ebdc9b1fa008d3e4f1d0dbbd97857f8f525336263e481696` | EFFECT_EDGE /`2E5` | `0x4FD18` | 32 | `c7cabe696f27d8a94e026207e0f5f31450a6dddc55f9c6ac84e06d184fbb63fe` |
| core-model-adjunct-AMD | `data.cpk::battle/assist/ASSIST_P002.BED` | `0x820` / `39b278b30b23c7f2ae449bf2c3921fa2c54ba5d63a96e01e7c86b1e54db23dbc` | EFFECT_EDGE /`2E5` | `0x4C658` | 32 | `bbf5feefa1d36ce451134f652a8e10dffb7f1228eb2fe5cd1206e9d68ae92ddb` |
| core-model-adjunct-AMD | `data.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data.cpk::skill/15D.pac::15D.BED` | `0xFF20` / `0e40fd36aaab84d9d3d66a5bdcd5d855cd1a62a827de4212aae99160eac9367f` | EFFECT_EPL /`2E0` | `0x2D0B8` | 2048 | `f1216cb85ce7863a664faf6d6aa71f200fae46ecd94d6df6d6b21c37cc9f89d5` |
| core-model-adjunct-AMD | `data_c.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data_c.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_c.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data_c.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_ck.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data_ck.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_ck.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data_ck.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_de.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data_de.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_de.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data_de.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_e.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data_e.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_e.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data_e.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_es.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data_es.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_es.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data_es.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_fr.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data_fr.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_fr.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data_fr.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_it.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data_it.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_it.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data_it.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_k.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_EDGE /`2E5` | `0x5FD58` | 32 | `08aaf2dad998dd54e14a9f3e4e7b03c95c41488cbc4c669ceff88d1edc9d8206` |
| core-model-adjunct-AMD | `data_k.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0x72160` / `d9721294dbf40e27c9f1a08361453f31931be6cc1d1b29db985572ead642a98d` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| core-model-adjunct-AMD | `data_k.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_EDGE /`2E5` | `0x58B38` | 32 | `528d65dbf2c6bb6acdc3c7f2220327e83a735e5211bbe536835e4ac32b0d9fa8` |
| core-model-adjunct-AMD | `data_k.cpk::battle/boss/e215.bin::BED/e215_END.BED` | `0xD3B80` / `ab3294b8b5069a9a2ecfbe2204e76344359a06e061d90191f32a1fa0252a4360` | EFFECT_TRACK /`2E3` | `0x58B70` | 128 | `1c2397fcb6eee64b7855955c73a4d409b91926d1d64a02196d705a64454cdf6b` |
| standalone-AMD | `data.cpk::field/LIGHTNING.AMD` | `0x0` / `a2ffa9ccffd2094881f02d46bdbbf51cd1d2e20a4ded1f06a3597bd7a2c18a73` | EFFECT_EPL /`2E2` | `0x198` | 1760 | `2bdf0df1ea70ea65115358be4c1813df6d973a8b782d9e5313585fced5a7751f` |
| standalone-AMD | `data.cpk::field/L_FLASH.AMD` | `0x0` / `183ca8df3ef091022f43e800d314f8101028427a8b413707fb122923192b8c28` | EFFECT_EPL /`2E2` | `0x198` | 864 | `44105fdc98e3b47597099d3c6fc1129f990ce639224c73ea6c7039a4c78ac3d5` |
| standalone-AMD | `data.cpk::field/bug.AMD` | `0x0` / `42e728e0b80c2d5f867347ec5fa44287df757218525fbd2a16f0081c12cc4c63` | EFFECT_EPL /`2E2` | `0x5738` | 1184 | `2cdccb4f692ad0fb89f7c6d27d0eef8be8014ba7642c862af3bd9a9c9ae7bfb2` |
| standalone-AMD | `data.cpk::field/grmd/fobj102.AMD` | `0x0` / `8912d63f8fdadff97553aed671895d6fcc4e588b0963f017a5f6e20546e5b956` | EFFECT_EPL /`2E2` | `0x1158` | 1792 | `407dce6398cc046993449657120ea743bbd85de5fa0990b302c03d74e83b0e49` |
| standalone-AMD | `data.cpk::field/grmd/fobj102.AMD` | `0x0` / `8912d63f8fdadff97553aed671895d6fcc4e588b0963f017a5f6e20546e5b956` | EFFECT_EPL /`2E2` | `0x1870` | 672 | `ce7b4cd2e9d8af5e4cfb08a7b5ab62eed39bcac816c6d2f96a5cb952c68934a4` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x0` / `8642682c130d45cb15c809912470e9c93308ff071999f0014ac3f4b444539e66` | EFFECT_EPL /`2E0` | `0x1C138` | 3264 | `d75cdf5a48a9cd04e7a4e1583caca6807c2c2686905f3b63b6facba6f101c122` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x0` / `8642682c130d45cb15c809912470e9c93308ff071999f0014ac3f4b444539e66` | EFFECT_EPL /`2E0` | `0x1CE10` | 1280 | `3886fdf50a0602c199d5e9fa1471b520b017053d8a2a4e56155c4e53436f3be7` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x0` / `8642682c130d45cb15c809912470e9c93308ff071999f0014ac3f4b444539e66` | EFFECT_EPL /`2E2` | `0x6818` | 22016 | `1f23077cc875245be9c3a3ce5507ae5c46dfeeab16dd7cdd85cb80e90d3b46c8` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x0` / `8642682c130d45cb15c809912470e9c93308ff071999f0014ac3f4b444539e66` | EFFECT_EPL /`2E2` | `0xBE30` | 24064 | `d355ff031d79f402d6d2ca624339b7b07aaaaaac710f93d440a84ec1bd4467ca` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x0` / `8642682c130d45cb15c809912470e9c93308ff071999f0014ac3f4b444539e66` | EFFECT_EPL /`2E2` | `0x11C48` | 22752 | `68ddea13070551355d3583b556062968331089c31d513f066ba5d79d9ae1ac73` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x0` / `8642682c130d45cb15c809912470e9c93308ff071999f0014ac3f4b444539e66` | EFFECT_EPL /`2E2` | `0x17540` | 19424 | `e1c6a50e28137b967a2f27db185316f78fd1d8eee2c2080803e9efbe73e3bb5c` |
| standalone-AMD | `data.cpk::field/pack/f001_001_rmd.arc::m001_006.AMD` | `0x0` / `f8a9b4922a1d6d13255cac26d95a4e13514b92cfe119e894740ca2d4f53e8d9c` | EFFECT_EPL /`2E2` | `0x158` | 672 | `39c0b99f3c810937daa1d03a9f3f2d05c0abeac27ba066f11166111c869819f1` |
| standalone-AMD | `data.cpk::field/pack/f001_001_rmd.arc::m001_017.AMD` | `0x0` / `8facde847e9cc81bc8b9262f16f87d166fd379b5d800a5d1e870160cb9700d93` | EFFECT_EPL /`2E2` | `0x198` | 864 | `44105fdc98e3b47597099d3c6fc1129f990ce639224c73ea6c7039a4c78ac3d5` |
| standalone-AMD | `data.cpk::field/pack/f004_003.arc::f004_003.AMD` | `0x0` / `32ffe6e32c5e42ccee8cea5d3e4d33ab81a69aefec5b39fa7721a70bd9ddd196` | EFFECT_EPL /`2E2` | `0xD2138` | 672 | `f05b03ba8327bf1166d866865fd6fa9116db78f55ca741d8cd171ad643e749a6` |
| standalone-AMD | `data.cpk::field/pack/f006_001_rmd.arc::m006_011.AMD` | `0x0` / `ed8bb0a8cfb39429c66818b395f0103604315310d7b1c19e708b3b72fdababe2` | EFFECT_EPL /`2E2` | `0x7598` | 2272 | `f7e38bdf1217d74483518da28893853f0270f65d803b91363ed64e6531b47606` |
| standalone-AMD | `data.cpk::field/pack/f006_001_rmd.arc::m006_016.AMD` | `0x0` / `08928128d004c6f585fd68776be8eab574cd8e3bc72616ff26a75589ae20d0dd` | EFFECT_EPL /`2E2` | `0xB2578` | 1152 | `51fc5193de268954a66fd844a95724d31fb4b7206f38c5590e5646d23fed8730` |
| standalone-AMD | `data.cpk::field/pack/f006_002_rmd.arc::m006_016.AMD` | `0x0` / `08928128d004c6f585fd68776be8eab574cd8e3bc72616ff26a75589ae20d0dd` | EFFECT_EPL /`2E2` | `0xB2578` | 1152 | `51fc5193de268954a66fd844a95724d31fb4b7206f38c5590e5646d23fed8730` |
| standalone-AMD | `data.cpk::field/pack/f006_003_rmd.arc::m006_016.AMD` | `0x0` / `08928128d004c6f585fd68776be8eab574cd8e3bc72616ff26a75589ae20d0dd` | EFFECT_EPL /`2E2` | `0xB2578` | 1152 | `51fc5193de268954a66fd844a95724d31fb4b7206f38c5590e5646d23fed8730` |
| standalone-AMD | `data.cpk::field/pack/f006_004_rmd.arc::m006_041.AMD` | `0x0` / `a0550399bf8a6061f6db7c9fa867b55abb11f75851f1ae9783d959ba04f74243` | EFFECT_EPL /`2E2` | `0x9298` | 2272 | `db1c4067b509fbcb50c549bf127a4dbda6c1f5bf649e88a8b9702baf78464499` |
| standalone-AMD | `data.cpk::field/pack/f006_004_rmd.arc::m006_044.AMD` | `0x0` / `b2358848a779640374dd393192f63ffa2a92dab70ec2430f844b15519bed9495` | EFFECT_EPL /`2E2` | `0x1B6E78` | 1152 | `db0953ec52cb3b23abf8fdc2baf4adb2e981015b83282936bf1392a7c29d160a` |
| standalone-AMD | `data.cpk::field/pack/f006_005_rmd.arc::m006_053.AMD` | `0x0` / `4902f724af4ada736b03094e75484b7151442c4162ed2011d63898da80109cd5` | EFFECT_EPL /`2E2` | `0x1B42D8` | 1152 | `db0953ec52cb3b23abf8fdc2baf4adb2e981015b83282936bf1392a7c29d160a` |
| standalone-AMD | `data.cpk::field/pack/f006_006_rmd.arc::m006_611.AMD` | `0x0` / `2fce80071effb5000c26caadd4a5ad48ea800cf6cc3f76338453fc81d42a1c78` | EFFECT_EPL /`2E2` | `0x1158` | 1792 | `407dce6398cc046993449657120ea743bbd85de5fa0990b302c03d74e83b0e49` |
| standalone-AMD | `data.cpk::field/pack/f006_006_rmd.arc::m006_611.AMD` | `0x0` / `2fce80071effb5000c26caadd4a5ad48ea800cf6cc3f76338453fc81d42a1c78` | EFFECT_EPL /`2E2` | `0x1870` | 672 | `ce7b4cd2e9d8af5e4cfb08a7b5ab62eed39bcac816c6d2f96a5cb952c68934a4` |
| standalone-AMD | `data.cpk::field/pack/f006_006_rmd.arc::m006_613.AMD` | `0x0` / `df038ecfef3b341e32eda9861e895025ed1a56722ae17db06f279b9149e92f33` | EFFECT_EPL /`2E2` | `0x43138` | 1152 | `bf6354765800c85b97d21e59bd1c81927b697954ebbe6b3faa850b112f9a5d0d` |
| standalone-AMD | `data.cpk::field/pack/f006_007_rmd.arc::m006_077.AMD` | `0x0` / `435b0995d588c3c274f5eb7332a37a1579d5ed2a97c88e68178097a214fa73e9` | EFFECT_EPL /`2E2` | `0x35358` | 1152 | `bf6354765800c85b97d21e59bd1c81927b697954ebbe6b3faa850b112f9a5d0d` |
| standalone-AMD | `data.cpk::field/pack/f006_008_rmd.arc::m006_083.AMD` | `0x0` / `79c7a90cfc253938cb5c9741a3a050fedb09bbaa87f5d4ea5a9deaf2e202f3c8` | EFFECT_EPL /`2E2` | `0x1B6E18` | 1152 | `8d029ff8c7e59494685bd3e569cdf72ab2f5f574c7812d8fa4dbed90a52a2f0b` |
| standalone-AMD | `data.cpk::field/pack/f006_009.arc::f006_009.AMD` | `0x0` / `7174a3e059c19336cb63e0e059e11bb6b9b5d1b994b597067d092ca61f24d82f` | EFFECT_EPL /`2E2` | `0x139298` | 672 | `cb4670a29b42a6cfc54e43c5bff42f0d0bde68334be1a71375f7da9a6f7eb210` |
| standalone-AMD | `data.cpk::field/pack/f006_010_rmd.arc::m006_104.AMD` | `0x0` / `3deec035a91356464bfcd6d5c47d2faec3e8d22a9106cc313ac2fedecb80f6e2` | EFFECT_EPL /`2E2` | `0x1B8` | 1152 | `bf6354765800c85b97d21e59bd1c81927b697954ebbe6b3faa850b112f9a5d0d` |
| standalone-AMD | `data.cpk::field/pack/f006_013_rmd.arc::m006_137.AMD` | `0x0` / `bbc5c579543f1e80f5dae40f7cacaa9eca447def32e5c1dbf6369a55c0c37278` | EFFECT_EPL /`2E2` | `0x34DF8` | 1152 | `8d029ff8c7e59494685bd3e569cdf72ab2f5f574c7812d8fa4dbed90a52a2f0b` |
| standalone-AMD | `data.cpk::field/pack/f006_015_rmd.arc::m006_156.AMD` | `0x0` / `27a670c740492d40bbbe4612572bc186039431a6e74042a31c26db33b503f939` | EFFECT_EPL /`2E2` | `0xD878` | 2272 | `db1c4067b509fbcb50c549bf127a4dbda6c1f5bf649e88a8b9702baf78464499` |
| standalone-AMD | `data.cpk::field/pack/f006_020.arc::f006_020.AMD` | `0x0` / `e1abed793c4cbb5af5bdcc6b19c7e6a2f0cb711038007eeef626e5bb7f851cdc` | EFFECT_EPL /`2E2` | `0x1764F8` | 672 | `9ca591342bdb5dc832999a330702d0545214b6e2656719a9c97c2dcc45dc6861` |
| standalone-AMD | `data.cpk::field/pack/f007_001_rmd.arc::m007_011.AMD` | `0x0` / `4e209367af2b4db165c10356c3cf9614f328e939cf21ecbbe6e8802d7bc6cad5` | EFFECT_EPL /`2E2` | `0x7CD8` | 2272 | `be008e6bb7aaf906b153ae727048a0866828aae26bacfaf52ad077ba4b7d734f` |
| standalone-AMD | `data.cpk::field/pack/f007_002_rmd.arc::m007_122.AMD` | `0x0` / `e3c70a61711ec05d33e58ac8f68c1d070d9f3620127eac0ba767f1d61f63d26c` | EFFECT_EPL /`2E2` | `0x4F38` | 18016 | `7003f76a16d774365e687ed3b7dd5b12480faed369aa13e4701544728c9cbb5f` |
| standalone-AMD | `data.cpk::field/pack/f007_002_rmd.arc::m007_126.AMD` | `0x0` / `8aa9b24a725dd1cf2e36b0edba75eee3e5c3c30f26fb302e9b7612b24aa65600` | EFFECT_EPL /`2E2` | `0xD3058` | 672 | `bfd268a606b590ff2f0862f0eb346307c9246fa7783e4f0c186ceae11a72bfd3` |
| standalone-AMD | `data.cpk::field/pack/f007_003_rmd.arc::m007_032.AMD` | `0x0` / `b499fba556733fe08641ba07b3c18b1da9b4c6a788c45109171965d290e39130` | EFFECT_EPL /`2E0` | `0x158D8` | 672 | `7e2faa1a81dd1a0adab73986e0cec8b8dd56ff6b165169fe5b1df5a9b2b2cf7b` |
| standalone-AMD | `data.cpk::field/pack/f007_003_rmd.arc::m007_032.AMD` | `0x0` / `b499fba556733fe08641ba07b3c18b1da9b4c6a788c45109171965d290e39130` | EFFECT_EPL /`2E0` | `0x15B90` | 672 | `90d0fbfa0182dfaf127475bdda7f841fa7b144814b4217264efff1e0cd12191f` |
| standalone-AMD | `data.cpk::field/pack/f007_003_rmd.arc::m007_315.AMD` | `0x0` / `43efdaf16c239f88fe4d92b99bf489e27b519260c119312407637b59e51e03b4` | EFFECT_EPL /`2E2` | `0xAC058` | 672 | `ac5176c8441c4e2ca88f2dd94fe8d6e049c5a23a5f84b471acc3d3dd98eeb7f9` |
| standalone-AMD | `data.cpk::field/pack/f008_001_rmd.arc::m008_005.AMD` | `0x0` / `bd436e07cd57e40be6c48389675ee7854fa0f1637aef8f0bec88df28b202df71` | EFFECT_EPL /`2E2` | `0x198` | 1760 | `2bdf0df1ea70ea65115358be4c1813df6d973a8b782d9e5313585fced5a7751f` |
| standalone-AMD | `data.cpk::field/pack/f008_001_rmd.arc::m008_013.AMD` | `0x0` / `e990ae1afac672bec369b9201433535dedfd8a6c317eeb04a76ecf25549f8a5d` | EFFECT_EPL /`2E2` | `0x561D8` | 2272 | `4cf11476a675abb46e5b749c37efa16480676e3f4ffda5df4afd0055d55fc464` |
| standalone-AMD | `data.cpk::field/pack/f008_002_rmd.arc::m008_022.AMD` | `0x0` / `2206eadb053c38b35cec45a7c64d8d2a38dc71252a6986e8bbf066c5e5fdbd30` | EFFECT_EPL /`2E2` | `0x49F58` | 2272 | `ededabe03608aa0621e53deb36397553afb7cb98a3fa5bdbe5e3e723fb611d4a` |
| standalone-AMD | `data.cpk::field/pack/f008_002_rmd.arc::m008_027.AMD` | `0x0` / `2fce80071effb5000c26caadd4a5ad48ea800cf6cc3f76338453fc81d42a1c78` | EFFECT_EPL /`2E2` | `0x1158` | 1792 | `407dce6398cc046993449657120ea743bbd85de5fa0990b302c03d74e83b0e49` |
| standalone-AMD | `data.cpk::field/pack/f008_002_rmd.arc::m008_027.AMD` | `0x0` / `2fce80071effb5000c26caadd4a5ad48ea800cf6cc3f76338453fc81d42a1c78` | EFFECT_EPL /`2E2` | `0x1870` | 672 | `ce7b4cd2e9d8af5e4cfb08a7b5ab62eed39bcac816c6d2f96a5cb952c68934a4` |
| standalone-AMD | `data.cpk::field/pack/f008_003.arc::f008_003.AMD` | `0x0` / `5d16aee5ab56e3634e2e0246f7b0ad002db94a4b7f174a8f1bb75e672779a165` | EFFECT_EPL /`2E2` | `0xD3158` | 8992 | `2acba5a249a05c3601d83d7ca31065bb77f700134b2b53664af8d7dfe73d14d8` |
| standalone-AMD | `data.cpk::field/pack/f008_004.arc::f008_004.AMD` | `0x0` / `5bf0efa96e92986a913592d356f521189a45a6ef3d24c55414336e88861e4525` | EFFECT_EPL /`2E2` | `0x13ADD8` | 1664 | `1afaf99a68906a7ef705458652468aa75613be005fb1272c5cec779498094176` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_053.AMD` | `0x0` / `59d1ac781f1d99db479d228d04a1ba770d10de967a3758fdb7fdc33d98c6d20d` | EFFECT_EPL /`2E2` | `0x9618` | 672 | `e1fd5dcdaf8fb6e54ac29e7eba6fce16f8db81316bae83637ba3f7dfc737d992` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_054.AMD` | `0x0` / `fae7a015169ff24f5017d2fb3475259a4959db686823185596a5ae88e36b072e` | EFFECT_EPL /`2E2` | `0x9218` | 672 | `e1fd5dcdaf8fb6e54ac29e7eba6fce16f8db81316bae83637ba3f7dfc737d992` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_055.AMD` | `0x0` / `62d45ad971015562af47cd5503e04a72ecb63869368fed399385f5e6d3a1e675` | EFFECT_EPL /`2E2` | `0x8E78` | 672 | `e1fd5dcdaf8fb6e54ac29e7eba6fce16f8db81316bae83637ba3f7dfc737d992` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_056.AMD` | `0x0` / `7fa54573572cfb210d15a29a845c66b7e4244db9cbb610eb99385ce5e85d39c9` | EFFECT_EPL /`2E2` | `0x95B8` | 672 | `e1fd5dcdaf8fb6e54ac29e7eba6fce16f8db81316bae83637ba3f7dfc737d992` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_057.AMD` | `0x0` / `9181cae2467c1776f9e0ebb997b53f0d0bb39f51e0436329480111b74b5d99c2` | EFFECT_EPL /`2E2` | `0x8818` | 672 | `e1fd5dcdaf8fb6e54ac29e7eba6fce16f8db81316bae83637ba3f7dfc737d992` |
| standalone-AMD | `data.cpk::field/pack/f008_006.arc::f008_006.AMD` | `0x0` / `61c8bdff0ff0305ed7ee5e081cc28baa0d2216622244665ed2a0c142523f74a2` | EFFECT_EPL /`2E2` | `0x164A78` | 672 | `e8188b602b5bd7301a5628081f5e140f21cc26db369942cf23cfe72cb9000992` |
| standalone-AMD | `data.cpk::field/pack/f008_006.arc::f008_006.AMD` | `0x0` / `61c8bdff0ff0305ed7ee5e081cc28baa0d2216622244665ed2a0c142523f74a2` | EFFECT_EPL /`2E2` | `0x164D30` | 672 | `c942be52711185fd23fdb18536ae14e3546471c5a8b24ec5057fa5754798de47` |
| standalone-AMD | `data.cpk::field/pack/f008_010_rmd.arc::m008_005.AMD` | `0x0` / `bd436e07cd57e40be6c48389675ee7854fa0f1637aef8f0bec88df28b202df71` | EFFECT_EPL /`2E2` | `0x198` | 1760 | `2bdf0df1ea70ea65115358be4c1813df6d973a8b782d9e5313585fced5a7751f` |
| standalone-AMD | `data.cpk::field/pack/f008_010_rmd.arc::m008_013.AMD` | `0x0` / `e990ae1afac672bec369b9201433535dedfd8a6c317eeb04a76ecf25549f8a5d` | EFFECT_EPL /`2E2` | `0x561D8` | 2272 | `4cf11476a675abb46e5b749c37efa16480676e3f4ffda5df4afd0055d55fc464` |
| standalone-AMD | `data.cpk::field/pack/f008_011.arc::f008_011.AMD` | `0x0` / `c09283994448df4b483bae55b1d5ad6d0571c1b69839784013b8b21a2903bc6a` | EFFECT_EPL /`2E2` | `0xFD9F8` | 672 | `e8188b602b5bd7301a5628081f5e140f21cc26db369942cf23cfe72cb9000992` |
| standalone-AMD | `data.cpk::field/pack/f008_011.arc::f008_011.AMD` | `0x0` / `c09283994448df4b483bae55b1d5ad6d0571c1b69839784013b8b21a2903bc6a` | EFFECT_EPL /`2E2` | `0xFDCB0` | 672 | `af8d0d0d173ab1ff4b5d71061fae9f4165505f4ba3390a009bba90401ff9ffc8` |
| standalone-AMD | `data.cpk::field/pack/f008_015.arc::f008_015.AMD` | `0x0` / `571efd9a7dce2f0f3ac5a03e1c28717f27a400cfe2413a1100a31c76c7f89666` | EFFECT_EPL /`2E2` | `0x89F18` | 8992 | `42c7ffaeeaedf9b223b25b75ed06c353f74ffdbdc9d454457caae7eedbdf0d49` |
| standalone-AMD | `data.cpk::field/pack/f009_001_rmd.arc::m009_002.AMD` | `0x0` / `53648f3d97b552b58a75f3fba63a918881f6570b670b68aef585f3f848569fc8` | EFFECT_EPL /`2E2` | `0x198` | 672 | `ac5176c8441c4e2ca88f2dd94fe8d6e049c5a23a5f84b471acc3d3dd98eeb7f9` |
| standalone-AMD | `data.cpk::field/pack/f009_004_rmd.arc::m009_044.AMD` | `0x0` / `00ca700bde63d501e55e503496a1bac47d99c9797651f97dfa8de8ef31c9136d` | EFFECT_EPL /`2E2` | `0x44478` | 672 | `bfd268a606b590ff2f0862f0eb346307c9246fa7783e4f0c186ceae11a72bfd3` |
| standalone-AMD | `data.cpk::field/pack/f010_001_rmd.arc::m010_011.AMD` | `0x0` / `8b1872731b2ff920764b3f07f3235c016e80242167449d9d8947ebd34e7b8b25` | EFFECT_EPL /`2E2` | `0xE4758` | 13056 | `6a81308b564a66a4b24373c8c6f20c1fa638e820b3fecd8624cba6409d59b82a` |
| standalone-AMD | `data.cpk::field/pack/f010_001_rmd.arc::m010_012.AMD` | `0x0` / `5d5d70da49c92f91a9edbc1ad61b1bd99b05584aa236d9cfe7a2051c6a6fdbc2` | EFFECT_EPL /`2E2` | `0x7EDB8` | 5888 | `4ff063852e331e162ac8e37ed00a8d0cd0e6d6bce5280520c1334ae50f483ba4` |
| standalone-AMD | `data.cpk::field/pack/f012_002_rmd.arc::m012_014.AMD` | `0x0` / `6874bc7a9370ecf3dbfa236b55c41dc0d3fef35a4add56c3353b9ce2ad25a8e0` | EFFECT_EPL /`2E2` | `0x2B578` | 672 | `6014e90434fe5ca1a09bca19eab4732f0e8cbc7daa0ab40f6f930e8ba9509500` |
| standalone-AMD | `data.cpk::field/pack/f013_008_rmd.arc::m013_081.AMD` | `0x0` / `d69219fe339576003b98176e9a3b3a08e0d966942680aa310753cbbb9b2edec9` | EFFECT_EPL /`2E2` | `0x9D1D8` | 13056 | `4e829e717b112b90a83d58c8f132e8c97d7691dbd43fba206c4b24741db6cc40` |
| standalone-AMD | `data.cpk::field/pack/f013_008_rmd.arc::m013_082.AMD` | `0x0` / `4709312bfea93b08a6d1273a645dc033908c3a2b0d29ab31547f908f6dfa61ed` | EFFECT_EPL /`2E2` | `0x7EE78` | 11968 | `247948c2653f551ee6bfa333e3de248f3ad2defa774e54fab4993c689527d349` |
| standalone-AMD | `data.cpk::field/pack/f015_001.arc::f015_001.AMD` | `0x0` / `fafb1e02a2292a5c7e9e485f72dac6ff6ecf80f18f6d22f01eb0b2d7cc1e1525` | EFFECT_EPL /`2E2` | `0x17B258` | 79968 | `870ee607ef10131e2733687fcd9c8f69ed9e95bb4de9d7c8552c6dc7abee815b` |
| standalone-AMD | `data.cpk::field/pack/f015_003.arc::f015_003.AMD` | `0x0` / `59b759afc978c7c7286537eed70433b6bd7b18c4509009756937ebc672e6083a` | EFFECT_EPL /`2E2` | `0xE14F8` | 1184 | `102621c1b784a2cef2489a5ef2511c6a7e1e46f4ee218cbc71dffab6a523a5d8` |
| standalone-AMD | `data.cpk::field/pack/f016_004_rmd.arc::m016_040.AMD` | `0x0` / `8a15a178e3101df7ecb344cf5eb0187abe8e931408ff0c1dd537faad63bb97ca` | EFFECT_EPL /`2E2` | `0x8118` | 672 | `5f5f7576cbb1997afd0522bfe8261719984480d87f698d6ce80be59eeefb9828` |
| standalone-AMD | `data.cpk::field/pack/f017_001_rmd.arc::m017_011.AMD` | `0x0` / `c64eba3bec4b502e424ffe6dc86f7a66be1671b19a35aa964a99bbcd7c529dd7` | EFFECT_EPL /`2E2` | `0x7EF8` | 7072 | `e2e686cf43a6f07f1b67c10636cf540bc6bf6c9f9d47d013c8ed820193ad8759` |
| standalone-AMD | `data.cpk::field/pack/f017_002_rmd.arc::m017_012.AMD` | `0x0` / `4ae74d71a1e43811b4abe744433d79769dda5c48721fc95656a73af4bd75043e` | EFFECT_EPL /`2E2` | `0x7F18` | 7072 | `001f325bd0a335891359b36735777381f3a2c3bfe483be96df04a9113996b56c` |
| standalone-AMD | `data.cpk::field/pack/f017_007.arc::f017_007.AMD` | `0x0` / `67894b67a0a8ca4d97e17283c80812f01707d8baa1733d6300598262a788c57e` | EFFECT_EPL /`2E2` | `0xEB1B8` | 672 | `37f5d2bd95c8c7d9bfaaf84a6394c99d89d6c9dfc55fc79ce0f143b72cd1a0ee` |
| standalone-AMD | `data.cpk::field/pack/f018_001_rmd.arc::m018_001.AMD` | `0x0` / `2fce80071effb5000c26caadd4a5ad48ea800cf6cc3f76338453fc81d42a1c78` | EFFECT_EPL /`2E2` | `0x1158` | 1792 | `407dce6398cc046993449657120ea743bbd85de5fa0990b302c03d74e83b0e49` |
| standalone-AMD | `data.cpk::field/pack/f018_001_rmd.arc::m018_001.AMD` | `0x0` / `2fce80071effb5000c26caadd4a5ad48ea800cf6cc3f76338453fc81d42a1c78` | EFFECT_EPL /`2E2` | `0x1870` | 672 | `ce7b4cd2e9d8af5e4cfb08a7b5ab62eed39bcac816c6d2f96a5cb952c68934a4` |
| standalone-AMD | `data.cpk::field/pack/f018_003_rmd.arc::m018_034.AMD` | `0x0` / `b88caacdb76a49ddf91ea83ed0eef41aff4cba6b5cb8d5756c301b65513b0403` | EFFECT_EPL /`2E2` | `0xD78` | 1184 | `9af4033a5c3d1710523c5fc41ade220b8897ab2f25d3d546ab6b6441bc1536c6` |
| standalone-AMD | `data.cpk::field/pack/f018_004_rmd.arc::m018_041.AMD` | `0x0` / `2cf1256287ed3a38ff0668d1a75ed4ca2fc512dcb27736085c4ed7d0e50ec1cc` | EFFECT_EPL /`2E2` | `0xD498` | 672 | `ac5176c8441c4e2ca88f2dd94fe8d6e049c5a23a5f84b471acc3d3dd98eeb7f9` |
| standalone-AMD | `data.cpk::field/pack/f020_001.arc::f020_001.AMD` | `0x0` / `a0df8a1391bb98c151b03277e3aa0ed13e052881d976eef02ab974c158394fb4` | EFFECT_EPL /`2E2` | `0x234A78` | 2848 | `6059bc7513e9186003fca6b3fb57b494fd5758ce3fb8ac716f12ca4a6dd5c8a5` |
| standalone-AMD | `data.cpk::field/pack/f021_001.arc::f021_001.AMD` | `0x0` / `a5f4ba222a41e7b1bac4b1ff126aa1a958219f2a0b2c5fe15aff57b905f1d7c2` | EFFECT_EPL /`2E2` | `0x234058` | 672 | `4e4e6e60feb105e35f7abd1dcb770ab844dbfec3f4ffd5064806674fdc520f51` |
| standalone-AMD | `data.cpk::field/pack/f021_001_rmd.arc::fobj102.AMD` | `0x0` / `2fce80071effb5000c26caadd4a5ad48ea800cf6cc3f76338453fc81d42a1c78` | EFFECT_EPL /`2E2` | `0x1158` | 1792 | `407dce6398cc046993449657120ea743bbd85de5fa0990b302c03d74e83b0e49` |
| standalone-AMD | `data.cpk::field/pack/f021_001_rmd.arc::fobj102.AMD` | `0x0` / `2fce80071effb5000c26caadd4a5ad48ea800cf6cc3f76338453fc81d42a1c78` | EFFECT_EPL /`2E2` | `0x1870` | 672 | `ce7b4cd2e9d8af5e4cfb08a7b5ab62eed39bcac816c6d2f96a5cb952c68934a4` |
| standalone-AMD | `data.cpk::field/pack/f024_001.arc::f024_001.AMD` | `0x0` / `d20b5ca4eaccf74e6bb61772d7bf8f6821d6d47970eeb1117a0173c4a536e89e` | EFFECT_EPL /`2E2` | `0x102458` | 672 | `6cb8629185949dad65e25e7bb2df82b90173ee2a429b247814b92bbbf7f03f10` |
| standalone-AMD | `data.cpk::field/pack/f024_002.arc::f024_002.AMD` | `0x0` / `199959f6de115677d197fe907e53960b386890417fc26bd87746f2fb8547a4d9` | EFFECT_EPL /`2E2` | `0x181B58` | 736 | `7c9783e369de346c93b4e1037bddb931e93b018abfe8f8835a8d7527ddcf4b39` |
| standalone-AMD | `data.cpk::field/pack/f025_001.arc::f025_001.AMD` | `0x0` / `e922ba84c7b6b709a8616cc909f6e91434aa701b1e4223e9b43344c9873a3d76` | EFFECT_EPL /`2E2` | `0x1414B8` | 672 | `739dc5ec83257976eba41f3826ccb4151d5642e0629e779589c74860f3ba6b72` |
| standalone-AMD | `data.cpk::field/pack/f030_002.arc::f030_002.AMD` | `0x0` / `f7eeef3e3d96a9a244783c5c239b15c2cc05d2bc25f61c0534fe055533372f2a` | EFFECT_EPL /`2E2` | `0x10AE38` | 18048 | `52f1ed572d251d4b3a57a7f9eab1e301f8b1011347c09a0e2acb919292795d5d` |
| standalone-AMD | `data.cpk::field/pack/f030_002.arc::f030_002.AMD` | `0x0` / `f7eeef3e3d96a9a244783c5c239b15c2cc05d2bc25f61c0534fe055533372f2a` | EFFECT_EPL /`2E2` | `0x10F4D0` | 896 | `348cd08a0ddbfa6d623d1cc926cd8d2944240b13dc0f06310042a6986c1b7f30` |
| standalone-AMD | `data.cpk::field/pack/f031_001.arc::f031_001.AMD` | `0x0` / `27308802706f338f9decae4307d0544cdb6e8a8747caeadf191306592400f2a8` | EFFECT_EPL /`2E2` | `0x34F098` | 67648 | `90570257410fb00521b40e3497b66fd12f9ebfd7a18eeef650c7aba176ddea32` |
| standalone-AMD | `data.cpk::field/pack/f031_002.arc::f031_002.AMD` | `0x0` / `fbd426e72d8fd73dfe733fce797b7676db04620ee2e026f15d9a49f3ec29f20a` | EFFECT_EPL /`2E2` | `0x313D38` | 4000 | `62b730b8a128ddf0552ad2d751b97129cb84740f04f347cd358de41114339352` |
| standalone-AMD | `data.cpk::field/pack/f031_002.arc::f031_002.AMD` | `0x0` / `fbd426e72d8fd73dfe733fce797b7676db04620ee2e026f15d9a49f3ec29f20a` | EFFECT_EPL /`2E2` | `0x314CF0` | 4000 | `a6f0ff1d50f80b0fd13ea9ad71a18aa15ccb90f461b316f71206783f94764da5` |
| standalone-AMD | `data.cpk::field/pack/f048_000.arc::f048_001.AMD` | `0x0` / `cba246f4ab65e0497f1482e60a73750c8f64c30e1166f9b0cad396221b6ed5ca` | EFFECT_EPL /`2E2` | `0x35158` | 2848 | `adc075b542d9241207be43003bdda33dfddf8872ea75076dc6695405f3b96366` |
| standalone-AMD | `data.cpk::field/pack/f048_000.arc::f048_007.AMD` | `0x0` / `5197563185eac67856d04c4a909823d01aa4889ddceb8f4948f6cffcd09865f4` | EFFECT_EPL /`2E2` | `0x3A0B8` | 2848 | `db33becf190d043dbc85d48b6ebb3c889d71b7b39d9ae0157d2dae35dbdb7444` |
| standalone-AMD | `data.cpk::field/pack/f048_001.arc::f048_008.AMD` | `0x0` / `3581a07ab26bb6c1bd1a8129ae47b6b9422fd2ee834b0421f290d9b3ed3cb17a` | EFFECT_EPL /`2E2` | `0x3A018` | 2848 | `db33becf190d043dbc85d48b6ebb3c889d71b7b39d9ae0157d2dae35dbdb7444` |
| standalone-AMD | `data.cpk::field/pack/f100_002.arc::f100_002.AMD` | `0x0` / `5b5907d7419046db342a4927016f5186bccc7749833fdd76c229fd3579cfc704` | EFFECT_EPL /`2E2` | `0x282D8` | 18272 | `673e7309aefaa28856da9ae800c017b79061cb83f796c396beaa2bffaeb2f3f9` |
| standalone-AMD | `data.cpk::field/pack/f100_003.arc::f100_003.AMD` | `0x0` / `991168b1e9c009e72e493b59806ecaa0fc422e3592b013a6b966240e1da9f51e` | EFFECT_EPL /`2E2` | `0x439F8` | 2848 | `db33becf190d043dbc85d48b6ebb3c889d71b7b39d9ae0157d2dae35dbdb7444` |
| standalone-AMD | `data.cpk::field/pack/f100_003.arc::f100_003.AMD` | `0x0` / `991168b1e9c009e72e493b59806ecaa0fc422e3592b013a6b966240e1da9f51e` | EFFECT_EPL /`2E2` | `0x44530` | 736 | `fd1019c7d6f46e2a18a87934c6f74045ef23819f26a96c962f4b510e1cd0da83` |
| standalone-AMD | `data.cpk::field/pack/f222_001.arc::f222_001.AMD` | `0x0` / `8f4b1f61dc7d7d1c5a3be3f6beefcfe1b7ad9e3ae6db4adc945fd3bbf4c6e86a` | EFFECT_EPL /`2E2` | `0xD23D8` | 68544 | `bdd3532f056b3dc9dc757dd91f8dbe0aa15a71b191b98e4327bc1869815fea9e` |
| standalone-AMD | `data.cpk::field/pack/f222_002.arc::f222_002.AMD` | `0x0` / `b2769a8d2aea0e2ceaeaac01aae3a711e0d3471d22494932f74dcc88bffb6f13` | EFFECT_EPL /`2E2` | `0x87918` | 68544 | `2e51846ac4c255ecb58666b75d973f239fe211fba2f2e43ea124251172d1137d` |
| standalone-AMD | `data.cpk::field/pack/f222_003.arc::f222_003.AMD` | `0x0` / `3caf415c555e868340291481d7904b79c38b0acc777e651fd17ddc480e654bd3` | EFFECT_EPL /`2E2` | `0x4B18` | 9472 | `2fae1e06e0300721cb741198cde78d49bdeee18c897e1610a8eb8b57775919c4` |
| standalone-AMD | `data.cpk::field/pack/f240_001_rmd.arc::m240_001.AMD` | `0x0` / `fa86006dd1eec02f851ef901316ee159a3244dc5ab0f988b28df0a27f88b49ad` | EFFECT_EPL /`2E2` | `0x37CF8` | 68544 | `cf769676c45e5b7f7a2856c9a1e2ef70252bb818087c432b4a27dfd4c43841d4` |
| standalone-AMD | `data.cpk::field/pack/f240_002.arc::f240_002.AMD` | `0x0` / `759b5e35cfd1f26029481cf35eb002157195fe9ede6505792c7a577fc0e60d9d` | EFFECT_EPL /`2E2` | `0xA5858` | 68544 | `cf769676c45e5b7f7a2856c9a1e2ef70252bb818087c432b4a27dfd4c43841d4` |
| standalone-AMD | `data.cpk::field/pack/f240_003.arc::f240_003.AMD` | `0x0` / `c1a1fdd0ef08b4779e93fbd2153d4b616064d6f7768cb952ec48a74d1785c939` | EFFECT_EPL /`2E2` | `0xD38F8` | 68544 | `cf769676c45e5b7f7a2856c9a1e2ef70252bb818087c432b4a27dfd4c43841d4` |
| standalone-AMD | `data.cpk::field/pack/f241_001.arc::f241_001.AMD` | `0x0` / `c0898a19e248979f66bdaf78cff70a066e6105d0d87f7d6e57889e55b66f9507` | EFFECT_EPL /`2E2` | `0xC5278` | 68544 | `2e51846ac4c255ecb58666b75d973f239fe211fba2f2e43ea124251172d1137d` |
| standalone-AMD | `data.cpk::field/pack/f241_002.arc::f241_002.AMD` | `0x0` / `35bf458b2790b198633edeaf0da6994bbe8232e5282f622f7762407f5f3b7061` | EFFECT_EPL /`2E2` | `0xBB078` | 68544 | `68f3696df1ad3a32d8bd35c8d8967ebec416733b18614446c9f0324d05969aea` |
| standalone-AMD | `data.cpk::field/pack/f242_001.arc::f242_001.AMD` | `0x0` / `2d34e1537a6aa5024f56fe66988375b342f4bf323fcf25a69dbed2aef8e0084a` | EFFECT_EPL /`2E2` | `0xAF58` | 68544 | `cf769676c45e5b7f7a2856c9a1e2ef70252bb818087c432b4a27dfd4c43841d4` |
| standalone-AMD | `data.cpk::field/pack/f242_002.arc::f242_002.AMD` | `0x0` / `163ab47275a914f9f0a402e5e1f7067f9d1ad321612bf9b8ed59cce433aad654` | EFFECT_EPL /`2E2` | `0x845F8` | 68544 | `cf769676c45e5b7f7a2856c9a1e2ef70252bb818087c432b4a27dfd4c43841d4` |
| standalone-AMD | `data.cpk::field/pack/f242_003.arc::f242_003.AMD` | `0x0` / `30e2959166366296f449592968a602519e5adf10fbb923ee0a2f4aa6c245838f` | EFFECT_EPL /`2E2` | `0x814B8` | 68544 | `68f3696df1ad3a32d8bd35c8d8967ebec416733b18614446c9f0324d05969aea` |
| standalone-AMD | `data.cpk::field/pack/f244_001.arc::f244_001.AMD` | `0x0` / `8acdfca364afaae29f312b52971c84c6ee9202dad5059c5aa9ccbc1812748380` | EFFECT_EPL /`2E2` | `0xC2198` | 68544 | `cf769676c45e5b7f7a2856c9a1e2ef70252bb818087c432b4a27dfd4c43841d4` |
| standalone-AMD | `data.cpk::field/pack/f244_003.arc::f244_003.AMD` | `0x0` / `272769b1e2b86b027ff210d9591abd002265d176d92d88e725140e05322c53c7` | EFFECT_EPL /`2E2` | `0x4B018` | 68544 | `d66d85f761514eedfccdeb8a0fb0ed0a57c485d16a0546836c1252194ff80f4a` |
| standalone-AMD | `data.cpk::field/pack/f245_001.arc::f245_001.AMD` | `0x0` / `2c5e1cb26137d7e72a703a8aced0c8d87b7168f4ad9ad5ad241eaff4ddd8ec9e` | EFFECT_EPL /`2E2` | `0xE54F8` | 68544 | `89347c3d950c72007c07933f59c97e97b5c5670e257eff5e7dd65cc5e90e50cb` |
| standalone-AMD | `data.cpk::field/pack/f245_002.arc::f245_002.AMD` | `0x0` / `0cf3274c7a60cbfbfb5ab8fa93781c8283c0725953e48f6b804a058b8791a10c` | EFFECT_EPL /`2E2` | `0xC40D8` | 68544 | `89347c3d950c72007c07933f59c97e97b5c5670e257eff5e7dd65cc5e90e50cb` |
| standalone-AMD | `data.cpk::field/pack/f246_001.arc::f246_001.AMD` | `0x0` / `699b333fbdee7e4a439205ad8413f5e9b677c6a7eb5a96d53207ba5678edfcb2` | EFFECT_EPL /`2E2` | `0xBD418` | 68544 | `2e51846ac4c255ecb58666b75d973f239fe211fba2f2e43ea124251172d1137d` |
| standalone-AMD | `data.cpk::field/pack/f248_001.arc::f248_001.AMD` | `0x0` / `5724eb2926022438ad04b1c8b3acb8cd76895a4a219a11be7296363e3e8f52fa` | EFFECT_EPL /`2E2` | `0x161D78` | 67648 | `2cbd89cfb287ec47192a9714b72f6905a99fb0f598b2059d0b534333581f9bbb` |
| standalone-AMD | `data.cpk::field/pack/object.arc::LIGHTNING.AMD` | `0x0` / `bd436e07cd57e40be6c48389675ee7854fa0f1637aef8f0bec88df28b202df71` | EFFECT_EPL /`2E2` | `0x198` | 1760 | `2bdf0df1ea70ea65115358be4c1813df6d973a8b782d9e5313585fced5a7751f` |
| standalone-AMD | `data.cpk::field/pack/object.arc::L_FLASH.AMD` | `0x0` / `8facde847e9cc81bc8b9262f16f87d166fd379b5d800a5d1e870160cb9700d93` | EFFECT_EPL /`2E2` | `0x198` | 864 | `44105fdc98e3b47597099d3c6fc1129f990ce639224c73ea6c7039a4c78ac3d5` |
| standalone-AMD | `data.cpk::model/npc2/n18801_0.AMD` | `0x0` / `c928607a38e8d571b13f3db87692636ecb9778d5ce042fee7aa005a9f17b7b0a` | EFFECT_EDGE /`2E5` | `0x32C58` | 32 | `c0b646b78f56e37b9f40a535015603a1826bfef400bc3f9e52d13f52801a5742` |
| standalone-AMD | `data.cpk::model/npc2/n18851_0.AMD` | `0x0` / `e5d58da58d19d25f9a203c957554700eea261a848cb7976299c5d38257abb4c1` | EFFECT_EDGE /`2E5` | `0x2A778` | 32 | `5a539e1063744c8c8e53d83c21e62bba43dec6cdbbacad7a5dd0e3ac08b2955c` |
| standalone-AMD | `data.cpk::model/npc2/n18901_0.AMD` | `0x0` / `c594a1d488e31314b34aa8230781882aaa2c5d4e2c19a4f13afb7a7a50c986d5` | EFFECT_EDGE /`2E5` | `0x2DC38` | 32 | `2f81b16bb68d8080fc7c2bf09140993cb3eb7c22e36d420241851e8422d08c96` |
| standalone-AMD | `data.cpk::model/npc2/n18951_0.AMD` | `0x0` / `8c930937b80b86f50dcfa17564ede963e6cc54600d83d5e49739b166019fdba9` | EFFECT_EDGE /`2E5` | `0x2A258` | 32 | `ad528c6085a1163fc6c01993e9b662f985378f6c863aed03c4b87383f59d530b` |
| standalone-AMD | `data.cpk::model/npc2/n19001_0.AMD` | `0x0` / `85af23ef65109d713e8d2aac55983e11548afb389a5d7532a937afc95d26b9b4` | EFFECT_EDGE /`2E5` | `0x2CFD8` | 32 | `309d8c48a699cf0f17a102ceade2b96c4aa583e323d97eedacadba1fd22cdee3` |
| standalone-AMD | `data.cpk::model/npc2/n19051_0.AMD` | `0x0` / `11a25e3b089640de2e0abeb9d5fddeb9f441380febc13bf244ef748675edf909` | EFFECT_EDGE /`2E5` | `0x3AF98` | 32 | `3a616fed23cd2dba4a5a4d456e4035ec55f4f22ffc63bde084ddfa9f70d44dc1` |
| standalone-AMD | `data.cpk::model/npc2/n19101_0.AMD` | `0x0` / `c490d1986267c06691bd0b69c786800abbe3583ba881bfe5abf2a889b67abf78` | EFFECT_EDGE /`2E5` | `0x294D8` | 32 | `0460cf5e51bb314a86c66e7ae593c275e00aa60c6b2115780941103d66575c4f` |
| standalone-AMD | `data.cpk::model/npc2/n19151_0.AMD` | `0x0` / `bc664db983b58dcd68dde0ecb106e8a9ba77fb344e14104a58ab085bb951ea78` | EFFECT_EDGE /`2E5` | `0x2CEB8` | 32 | `913bf6ac028cb28f4eb8a4e94af7c5ea74a0d502442b6b7160e51eea52ebb443` |
| standalone-AMD | `data.cpk::model/npc2/n19251_0.AMD` | `0x0` / `cf54e2089d90a37659b7e93e2cd2e5d985b7998759a28769c66342a2c6ff6b79` | EFFECT_EDGE /`2E5` | `0x2D3F8` | 32 | `17cfb6ad36166365ed7b84021a144b4fede4dcde95818ca2db26518c92cf078c` |
| standalone-AMD | `data.cpk::model/npc2/n19301_0.AMD` | `0x0` / `617cb3f23c04fd7ff6d6afd1aaa4101ec1ed6ba5f44a6cc0cb4c94cb9af33f99` | EFFECT_EDGE /`2E5` | `0x36110` | 32 | `170f413eb57bfb79ac764861ca4cdc28c756829272b2112afa6fd299584f1f4d` |
| standalone-AMD | `data.cpk::model/npc2/n19301_0.AMD` | `0x0` / `617cb3f23c04fd7ff6d6afd1aaa4101ec1ed6ba5f44a6cc0cb4c94cb9af33f99` | EFFECT_EPL /`2E2` | `0x31A78` | 18048 | `076305f6973fb286fe173e8bc9dd13cb5af8dcaa7c8f3765ba2267cf9f6da429` |
| standalone-AMD | `data.cpk::model/npc2/n19351_0.AMD` | `0x0` / `b6c4f794f69b26834f16edf1cdbec2e8c6b7fa82bc0f1f950c812fa2ac0bd273` | EFFECT_EDGE /`2E5` | `0x32FF8` | 32 | `cd7ee49b87dc6efb1ac67a136723d67d4b2947e83793fc80bd9f1ee38c2cc5ae` |
| standalone-AMD | `data.cpk::model/npc2/n19401_0.AMD` | `0x0` / `809f9760728e99d3c382b28f0b705f96a219a14a4b7582ac7bee03df69aa40a9` | EFFECT_EDGE /`2E5` | `0x2B158` | 32 | `f70562f007bd102cc6c0e35c5aeaf8dd9b133bd915c4aab293639eabe888490a` |
| standalone-AMD | `data.cpk::model/npc2/n19451_0.AMD` | `0x0` / `ec2221a383bf0ba0a98cf4f463af2aedddecc061c14f7339947ad58dc656388c` | EFFECT_EDGE /`2E5` | `0x5B6B8` | 32 | `8b7b6f64f4a2b5a4a98b31b040bbd1ee51cb0a56a5f60bfb56cb39dbafabd691` |
| standalone-AMD | `data.cpk::model/npc2/n19501_0.AMD` | `0x0` / `87fd535015d56bb0d9f03c2edc884254f79caa2eedc5f4f552c31f02a8baabc7` | EFFECT_EDGE /`2E5` | `0x2F938` | 32 | `99ac9f445c96101626cba160b09658f8812305fd7cb9bb66a35ad0492e30298f` |
| standalone-AMD | `data.cpk::model/npc2/n19551_0.AMD` | `0x0` / `8151766b96bf5a594af50d97e3f16d028cd76275d73ca0c0611872788d983d63` | EFFECT_EDGE /`2E5` | `0x288B8` | 32 | `fa1fe3cc870b4d8173ad4a8cb68af04423cdde7eb559b9160338a12c0a898176` |
| standalone-AMD | `data.cpk::model/npc2/n19601_0.AMD` | `0x0` / `fc9581353553aa4f2bf0e55bc30290187c7f3924777c23f6876166868b190682` | EFFECT_EDGE /`2E5` | `0x3E710` | 32 | `d6e76cec0b74298d13a64c0fce81cab3041c1284db37ccc106c3e18352c9dce1` |
| standalone-AMD | `data.cpk::model/npc2/n19601_0.AMD` | `0x0` / `fc9581353553aa4f2bf0e55bc30290187c7f3924777c23f6876166868b190682` | EFFECT_EPL /`2E2` | `0x3E2D8` | 1056 | `80e2698e3cde4067b85afa64b2402fa64e0af07f878eae1fdc75cac36418fdc0` |
| standalone-AMD | `data.cpk::model/npc2/n19651_0.AMD` | `0x0` / `c0ddddbfc125452824cfc0b3267d33dd34f1a80b9206d16766898b8d634da4f1` | EFFECT_EDGE /`2E5` | `0x3DF08` | 32 | `2564c08681aeeafce751c6117f9d46bd8899d82596757c130b97630f46b17193` |
| standalone-AMD | `data.cpk::model/npc2/n19651_0.AMD` | `0x0` / `c0ddddbfc125452824cfc0b3267d33dd34f1a80b9206d16766898b8d634da4f1` | EFFECT_EPL /`2E2` | `0x39AD8` | 8704 | `8e01d8caa020afdf8e9304c51131a9a67e406fee132e617d90e943c9af3e624c` |
| standalone-AMD | `data.cpk::model/npc2/n19651_0.AMD` | `0x0` / `c0ddddbfc125452824cfc0b3267d33dd34f1a80b9206d16766898b8d634da4f1` | EFFECT_EPL /`2E2` | `0x3BCF0` | 8704 | `e2086f0884bae4f77ee76e9672521d78100fbfbac360b016ba26334e555c0d45` |
| standalone-AMD | `data.cpk::model/npc2/n19701_0.AMD` | `0x0` / `ff545061e509c8903915a3af4ffce99706401a4e3acc472650cad8b477ee24d5` | EFFECT_EDGE /`2E5` | `0x3F218` | 32 | `1165dc2cef6f8fa29ac4ae6424aebac891635bb1586ce81593666d12e0082973` |
| standalone-AMD | `data.cpk::model/npc2/n19751_0.AMD` | `0x0` / `446ac3d0575541930e86628eaea3247f54f4771d21f94bec53f0128265a9a191` | EFFECT_EDGE /`2E5` | `0x340F8` | 32 | `227b93556b8f91c9283d677ba1b20a426fcad3a04b49c6f0bcb1d74e28c80ceb` |
| standalone-AMD | `data.cpk::model/npc2/n19801_0.AMD` | `0x0` / `6951849cb2aa9fa390c9f6bbf7ec9f6f72d08a4b891f59a684cd2361bf937a5c` | EFFECT_EDGE /`2E5` | `0x533F8` | 32 | `58ec02ef1607b894ff76709831dad428f1c05d6be6c0289eef34269cac930610` |
| standalone-AMD | `data.cpk::model/npc2/n19851_0.AMD` | `0x0` / `501555cfc161d6bfdfe13a84ea5ca47289353435b34bd9729616aadb32b50903` | EFFECT_EDGE /`2E5` | `0x35AB8` | 32 | `3d3f7dfabafe1945cf5b9cde7ac710de151de94b2a1254965c660a16d03cd2e1` |
| standalone-AMD | `data.cpk::model/npc2/n19901_0.AMD` | `0x0` / `9719e2f61cba44bd91cc904469341c5b649b2f5a20ec868557867e29c6174240` | EFFECT_EDGE /`2E5` | `0x2E2D8` | 32 | `2251b15e39a956def02b2b3fd31e9aebe4c3c1b3b6f1fdfacb90eaf6e7309a89` |
| standalone-AMD | `data.cpk::model/npc2/n23801_0.AMD` | `0x0` / `04eae853b6c5130e9a4b26cd91067a104478b3d193012e35f15c05cb28a8b43b` | EFFECT_EPL /`2E0` | `0x5D18` | 20160 | `179731f89e16807f773673b96dc60b7b804054e1ee9f2e1b76bc51fe99bdee06` |
| standalone-AMD | `data.cpk::model/npc2/n23891_0.AMD` | `0x0` / `e2000887d716a051f9c4aba53138310fcac9d1b328c0b96f94c7d92b36908629` | EFFECT_EPL /`2E2` | `0x41678` | 18016 | `7003f76a16d774365e687ed3b7dd5b12480faed369aa13e4701544728c9cbb5f` |
| standalone-AMD | `data.cpk::model/npc2/n23901_0.AMD` | `0x0` / `e6baf58ab3818a3036ab1eeaf58ae53a29aca0e57bdff67885ee3465943d63b5` | EFFECT_EPL /`2E2` | `0x41658` | 18016 | `7003f76a16d774365e687ed3b7dd5b12480faed369aa13e4701544728c9cbb5f` |
| standalone-AMD | `data.cpk::model/npc2/n23911_0.AMD` | `0x0` / `08d7a383fd6a9b0194fafcec60aa46bfb60dfb21324ce0f06374cad174ff93b6` | EFFECT_EPL /`2E2` | `0x10E38` | 18016 | `7003f76a16d774365e687ed3b7dd5b12480faed369aa13e4701544728c9cbb5f` |
| standalone-AMD | `data.cpk::model/npc2/n24073_0.AMD` | `0x0` / `a9f5de8dd32cc329e7905921a8dc89c35537e6f85e2deab4e129b8d99ccc1eff` | EFFECT_EPL /`2E2` | `0x5F8` | 11616 | `7c2d6bc63f6447ec4e5c16f461fc1a06230318b240ecdd4494be76c383700ef8` |
| standalone-AMD | `data.cpk::model/npc2/n24670_0.AMD` | `0x0` / `f3229a10ab336be5824a0b607cecd4c1e30a0fdee6e9128928d8fa5f53c2cfd9` | EFFECT_EPL /`2E2` | `0x5F8` | 5856 | `fc1e238593ae1ef7ffa5e2acccc0cdae3c20c4eb5bd3bd1597a8d578b7def960` |
| standalone-AMD | `data.cpk::model/npc2/n5151_0.AMD` | `0x0` / `2ea39ade9d1aae13a555a5b2055b5a0bceb2cdaea03551182acbd5443f720c3c` | EFFECT_EPL /`2E2` | `0x3C9B8` | 11520 | `082ad565607a980d64bb79408628d602c7a7d7abf7c8509d18281539709a9d37` |
| standalone-AMD | `data.cpk::model/npc2/n5251_0.AMD` | `0x0` / `bc534beb7f39c5b8e8a72ba615637f05502e8ea5e2899d52ed65ac6ee28a6a5e` | EFFECT_EPL /`2E2` | `0x40898` | 11520 | `082ad565607a980d64bb79408628d602c7a7d7abf7c8509d18281539709a9d37` |
| standalone-AMD | `data.cpk::model/npc2/n5301_0.AMD` | `0x0` / `d757a9dbdc15305d1b83505dcf2c2fd7aa6c29debe16471b133617b72a56d728` | EFFECT_EPL /`2E2` | `0x60178` | 11520 | `082ad565607a980d64bb79408628d602c7a7d7abf7c8509d18281539709a9d37` |
| standalone-AMD | `data.cpk::model/npc2/n5351_0.AMD` | `0x0` / `0ae5e788724082b4f2df1edf3e1436dca19fd1482260e02d683a666f15aa3a12` | EFFECT_EPL /`2E2` | `0x4AE78` | 11520 | `082ad565607a980d64bb79408628d602c7a7d7abf7c8509d18281539709a9d37` |
| standalone-AMD | `data.cpk::model/npc2/n5401_0.AMD` | `0x0` / `260bce45eaf1087dde6aeb8e59ebf026301edff5a9afb54845087cdee93c01c9` | EFFECT_EPL /`2E2` | `0x39538` | 11520 | `082ad565607a980d64bb79408628d602c7a7d7abf7c8509d18281539709a9d37` |
| standalone-AMD | `data.cpk::model/npc2/n5501_0.AMD` | `0x0` / `a57c89a2eb57b18a9dd528f163f10cb97333cf79eb4c481c35da02769aae8d06` | EFFECT_EPL /`2E2` | `0x20F18` | 11520 | `082ad565607a980d64bb79408628d602c7a7d7abf7c8509d18281539709a9d37` |
| standalone-AMD | `data.cpk::model/npc2/n5551_0.AMD` | `0x0` / `925b25bab6b2911b036c1fc619d3cc54e9e6bad6295ad7908bf87e8e63050df8` | EFFECT_EPL /`2E2` | `0x343B8` | 11520 | `082ad565607a980d64bb79408628d602c7a7d7abf7c8509d18281539709a9d37` |
| standalone-AMD | `data.cpk::model/npc2/n5602_0.AMD` | `0x0` / `cf60508738c8185062d62af77805c58a3a2eb2ae79e2633fa70c664d415fc01b` | EFFECT_EPL /`2E2` | `0x31AF8` | 18848 | `98df6fc014d2644d150a3c3f5b4f8c263f530dcc930184035cd33518f1e5213b` |
| standalone-AMD | `data.cpk::model/npc2/n5603_0.AMD` | `0x0` / `fb596717b676ad32cf0a856a95782380c050e235cf0504b522aba05b166f3920` | EFFECT_EPL /`2E2` | `0x3E538` | 11520 | `082ad565607a980d64bb79408628d602c7a7d7abf7c8509d18281539709a9d37` |
| standalone-AMD | `data.cpk::model/npc2/n5671_0.AMD` | `0x0` / `561164fe75767a3c5ca0329f0eab04f1f25283cb9d5346f591ceb24951603b8b` | EFFECT_EPL /`2E2` | `0x9E378` | 18496 | `6c22b818cbe5acc9896879ad0482fe2df47004da516c2452a561c26eb6b8cae4` |
| standalone-AMD | `data.cpk::model/npc2/n5711_0.AMD` | `0x0` / `1b6c704a772e9ab1570afa34558123283049bc7b471a845bdeb6d67b65172389` | EFFECT_ADDMOT /`2E4` | `0x3F138` | 160 | `f91d3e99a6a2d802cd7b62fce16655536582c0c6e13dcb1ab19eb851d88421ba` |
| standalone-AMD | `data.cpk::model/npc2/n5711_0.AMD` | `0x0` / `1b6c704a772e9ab1570afa34558123283049bc7b471a845bdeb6d67b65172389` | EFFECT_ADDMOT /`2E4` | `0x3F1F0` | 160 | `e1b2070795c3b55b7065a0052c85d8647ca10d01c7e4ff02008f06bc22499d81` |
| standalone-AMD | `data.cpk::model/pack/bc001_c12.pac::bc001_c12.AMD` | `0x0` / `2da355dd909292e8b790c8457f9816a2f2f28865aa34103607c1b14cfdde84f8` | EFFECT_EPL /`2E0` | `0x99738` | 2496 | `7b94b884a2748fc3931d8bef803d84ae748cbfc8eb810b255eca9bea184387ee` |
| standalone-AMD | `data.cpk::model/pack/bc001_c17.pac::bc001_c17.AMD` | `0x0` / `e2f99a6dddd6c07753ed9bc3e3d05830eaf5c6a48923a3052da336516cd4ddd3` | EFFECT_EPL /`2E0` | `0x96C58` | 2496 | `7b94b884a2748fc3931d8bef803d84ae748cbfc8eb810b255eca9bea184387ee` |
| standalone-AMD | `data.cpk::model/pack/em003.pac::em003.AMD` | `0x0` / `22580d8066e7f2959881b563ff8beb111a52059e226c81aeddcac799c78f1f71` | EFFECT_EPL /`2E0` | `0x15CA8` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em003.pac::em003.AMD` | `0x0` / `22580d8066e7f2959881b563ff8beb111a52059e226c81aeddcac799c78f1f71` | EFFECT_EPL /`2E2` | `0xCCD8` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em003.pac::em003.AMD` | `0x0` / `22580d8066e7f2959881b563ff8beb111a52059e226c81aeddcac799c78f1f71` | EFFECT_EPL /`2E2` | `0x159F0` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em00A.pac::em00A.AMD` | `0x0` / `2d64172c8a8203e31647981f3cf443118de282ecf7d4042a2c87e4c3f9126ec1` | EFFECT_EPL /`2E2` | `0x39798` | 1184 | `6d60a9f58dc93684fbf2ddf313919ed60602e9284f1515ff7b80912800da3cb8` |
| standalone-AMD | `data.cpk::model/pack/em017.pac::em017.AMD` | `0x0` / `1cc778752fd27c9a3e49472825d8f8731b39b4d6555c088080f1e8c61c124c33` | EFFECT_EPL /`2E0` | `0x15BE8` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em017.pac::em017.AMD` | `0x0` / `1cc778752fd27c9a3e49472825d8f8731b39b4d6555c088080f1e8c61c124c33` | EFFECT_EPL /`2E2` | `0xCC18` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em017.pac::em017.AMD` | `0x0` / `1cc778752fd27c9a3e49472825d8f8731b39b4d6555c088080f1e8c61c124c33` | EFFECT_EPL /`2E2` | `0xCED0` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x0` / `d8d9e7c784481e63199d041bb6e7cb9d4a7dc1e14813ec6cd96806b90696f005` | EFFECT_EPL /`2E0` | `0x5C498` | 1920 | `6a188292d05351cdd6522c2ac2660ddfb854d7d9f9eb3dd1e50843503b4d0d5f` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x0` / `d8d9e7c784481e63199d041bb6e7cb9d4a7dc1e14813ec6cd96806b90696f005` | EFFECT_EPL /`2E0` | `0x5CC30` | 1920 | `1c5e0bbd44ee597f6343c6dee87b9270fa207525ef1a22a09533cb15e07ded7d` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x0` / `3a4b032efe3e045bb84b02c8daca172dabb78f0f99d6ef4115539bb6941be590` | EFFECT_EPL /`2E0` | `0x5C498` | 1920 | `6a188292d05351cdd6522c2ac2660ddfb854d7d9f9eb3dd1e50843503b4d0d5f` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x0` / `3a4b032efe3e045bb84b02c8daca172dabb78f0f99d6ef4115539bb6941be590` | EFFECT_EPL /`2E0` | `0x5CC30` | 1920 | `1c5e0bbd44ee597f6343c6dee87b9270fa207525ef1a22a09533cb15e07ded7d` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x0` / `1b2fb8ce5970003d13427cc333b46d57813261cabe5163ac6067296fc02f38f8` | EFFECT_EPL /`2E0` | `0x5C498` | 1920 | `6a188292d05351cdd6522c2ac2660ddfb854d7d9f9eb3dd1e50843503b4d0d5f` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x0` / `1b2fb8ce5970003d13427cc333b46d57813261cabe5163ac6067296fc02f38f8` | EFFECT_EPL /`2E0` | `0x5CC30` | 1920 | `1c5e0bbd44ee597f6343c6dee87b9270fa207525ef1a22a09533cb15e07ded7d` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x0` / `b64233a6cf10cfe828081d775579041c1c8d062ca254d62247b0fbc6a8e747db` | EFFECT_EPL /`2E0` | `0x60918` | 1920 | `895bb4646a46a96218ea54d22ef0794a047ef9075bc329f544ef46096343688a` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x0` / `b64233a6cf10cfe828081d775579041c1c8d062ca254d62247b0fbc6a8e747db` | EFFECT_EPL /`2E0` | `0x610B0` | 1920 | `7312d2747c97a19432912fb7df58da3f54d297e4e70930bdf684d9da38f81f02` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac::em02C.AMD` | `0x0` / `e85e553ca1e14de7a4b737544523c20b2ba14e47ab750b5777532237e5a5ce0b` | EFFECT_EPL /`2E0` | `0x15408` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac::em02C.AMD` | `0x0` / `e85e553ca1e14de7a4b737544523c20b2ba14e47ab750b5777532237e5a5ce0b` | EFFECT_EPL /`2E2` | `0xC438` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac::em02C.AMD` | `0x0` / `e85e553ca1e14de7a4b737544523c20b2ba14e47ab750b5777532237e5a5ce0b` | EFFECT_EPL /`2E2` | `0x15150` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x0` / `87f6578dee8bf544a95a73dfc5bb65f2d677b8d1cb7519e7a5f44f7a9736ec67` | EFFECT_EPL /`2E0` | `0x33158` | 2688 | `589848ccfacf62107a00a5ba0084b1c1037f673a9a20e5c1a1055b1ee419e363` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x0` / `87f6578dee8bf544a95a73dfc5bb65f2d677b8d1cb7519e7a5f44f7a9736ec67` | EFFECT_EPL /`2E0` | `0x33BF0` | 2688 | `e1f7addd525682c5de6961d4f5eb9994d214e4cd6fc2e772795286efec246fd2` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x0` / `04cc9c18cd2371e41afed1d32ececba084e1650329ac40a99aff35f18f6f7121` | EFFECT_EPL /`2E0` | `0x33158` | 2688 | `589848ccfacf62107a00a5ba0084b1c1037f673a9a20e5c1a1055b1ee419e363` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x0` / `04cc9c18cd2371e41afed1d32ececba084e1650329ac40a99aff35f18f6f7121` | EFFECT_EPL /`2E0` | `0x33BF0` | 2688 | `e1f7addd525682c5de6961d4f5eb9994d214e4cd6fc2e772795286efec246fd2` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x0` / `fcb5754ae9a5b9c200c59cf8b52f9b179a018c637a6e77d1c3d9af4d39d28c7d` | EFFECT_EPL /`2E0` | `0x33158` | 2688 | `8c72d36c31ebeaa36be11efc333a6d02372cc383e1ab9b557456d04c12c427b9` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x0` / `fcb5754ae9a5b9c200c59cf8b52f9b179a018c637a6e77d1c3d9af4d39d28c7d` | EFFECT_EPL /`2E0` | `0x33BF0` | 2688 | `e1f7addd525682c5de6961d4f5eb9994d214e4cd6fc2e772795286efec246fd2` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x0` / `71afda66e47d3d8fee93dea97761616fa4432e1aa03d5f552bf3ba522d08cd89` | EFFECT_EPL /`2E0` | `0x34FF8` | 2688 | `84fb5bc56f5685ac46a63c3086c08e51cfc59640ff6835db5ec03fdd71270e70` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x0` / `71afda66e47d3d8fee93dea97761616fa4432e1aa03d5f552bf3ba522d08cd89` | EFFECT_EPL /`2E0` | `0x35A90` | 2688 | `b96bbd58e5ac3d3b03a7da7a06f94a039599da1e0abf9021e6b52c00a4295fa9` |
| standalone-AMD | `data.cpk::model/pack/em040.pac::em040.AMD` | `0x0` / `33fb399d6436c603e9219638ec463b561f001792085e8d867cf4b90c7c20140c` | EFFECT_EPL /`2E0` | `0x154C8` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em040.pac::em040.AMD` | `0x0` / `33fb399d6436c603e9219638ec463b561f001792085e8d867cf4b90c7c20140c` | EFFECT_EPL /`2E2` | `0xC4F8` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em040.pac::em040.AMD` | `0x0` / `33fb399d6436c603e9219638ec463b561f001792085e8d867cf4b90c7c20140c` | EFFECT_EPL /`2E2` | `0xC7B0` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em047.pac::em047.AMD` | `0x0` / `b6d5c478fc1ff475dff1561b6357fbd047b36ebc758e0983ef9275bfa20d7a66` | EFFECT_TRACK /`2E3` | `0x81C18` | 128 | `53f8219dbdccadfa227e4d9672bb89f2c3cf606de26225eb61a386acb38d3486` |
| standalone-AMD | `data.cpk::model/pack/em047.pac::em047.AMD` | `0x0` / `b6d5c478fc1ff475dff1561b6357fbd047b36ebc758e0983ef9275bfa20d7a66` | EFFECT_TRACK /`2E3` | `0x81CB0` | 128 | `15ef4b47ad1a53b59ef14dacffb6e96a5acb03167dc0ef0f8e45b2b4f5cf3d9b` |
| standalone-AMD | `data.cpk::model/pack/em048.pac::em048.AMD` | `0x0` / `a868375f617e04d58c799750d1333450eeac5880b8fef527ed0018b262b69b2b` | EFFECT_TRACK /`2E3` | `0x81298` | 128 | `325f44a07d3f6245a189be45f6700d64db83a54ee77706d016b5defbbc94716f` |
| standalone-AMD | `data.cpk::model/pack/em048.pac::em048.AMD` | `0x0` / `a868375f617e04d58c799750d1333450eeac5880b8fef527ed0018b262b69b2b` | EFFECT_TRACK /`2E3` | `0x81330` | 128 | `0e0839582c71fece1d4e6b59b7260cb39447b303e6057cfcc67948a6628d1f7e` |
| standalone-AMD | `data.cpk::model/pack/em049.pac::em049.AMD` | `0x0` / `2ce4ea117a23d4e5c59eb3c476c0610ac8e087ffb8af7d6982ddfcb6fd3f0a7b` | EFFECT_TRACK /`2E3` | `0x81C58` | 128 | `12e9ad5fc85ca24d27b2f13bf0450460ab7701edd55dd8f55de8ff77fcfbdf8a` |
| standalone-AMD | `data.cpk::model/pack/em049.pac::em049.AMD` | `0x0` / `2ce4ea117a23d4e5c59eb3c476c0610ac8e087ffb8af7d6982ddfcb6fd3f0a7b` | EFFECT_TRACK /`2E3` | `0x81CF0` | 128 | `1fb95a299f5765d01fae5ff72469c63f8e445ad1c0687e4a662b8b9094eb437a` |
| standalone-AMD | `data.cpk::model/pack/em04A.pac::em04A.AMD` | `0x0` / `25a8a9a73f5f255fcf87fac0d8e8edf8d2f68dbe5f9d5d0876129177323c0839` | EFFECT_TRACK /`2E3` | `0x80F78` | 128 | `6c1bde9125a657047bdd93c411d45d04620cc0f593cf95a3050d67ccd34266cd` |
| standalone-AMD | `data.cpk::model/pack/em04A.pac::em04A.AMD` | `0x0` / `25a8a9a73f5f255fcf87fac0d8e8edf8d2f68dbe5f9d5d0876129177323c0839` | EFFECT_TRACK /`2E3` | `0x81010` | 128 | `92bc1f93afee2b7bd00aefc27ff7b2b5f5004fe0cfe5fec77911934aa57205e8` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x33C98` | 3520 | `87ab6b176ab1dfb2925c39f978990e252a0e63599d4c99b335efbf2a8aa86b88` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x34A70` | 3520 | `26efd5b8a2faf0fe96672eef598461a4836c0abcfce3b9b64fd8c6f8aaaea7b4` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x35848` | 4256 | `1c45b72a09549da4b08b63bae09a0461f73053cc02ffc4f70d37d1ec2b712e41` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x36900` | 4256 | `9bc58c1f575894658e74e89e72c73939e5d271180c9778e827bba292cff9769b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x379B8` | 4256 | `1c1e57c1f4be790c006ed2d1162e23fbd011552c07f8ed85c2d42e6a5c595d7c` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x38A70` | 4256 | `c343c3ebc92c52e1864bb71e0cc7024d60d4f34509e096e28ee0c7c07ae9dbd1` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x39B28` | 4256 | `2cb0d8894c2c3c7e9100f34890b959f9e7131d07df15dade8c69770de9e61e6f` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x3ABE0` | 3520 | `2e46c77be1a0a8d027a002837454fc9bd0c33cc042137bc340caa244f45ac9f4` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x0` / `b18e07e6607f63b94f97e4a83ae1b3b6c05d5002ec3d7fdfb1074e11eed02969` | EFFECT_EPL /`2E0` | `0x3B9B8` | 3520 | `cd57f4d13dda25888605e998b1bf711a0b440610b56ac72ca5583653be421dce` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x33C98` | 3520 | `87ab6b176ab1dfb2925c39f978990e252a0e63599d4c99b335efbf2a8aa86b88` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x34A70` | 3520 | `26efd5b8a2faf0fe96672eef598461a4836c0abcfce3b9b64fd8c6f8aaaea7b4` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x35848` | 4256 | `1c45b72a09549da4b08b63bae09a0461f73053cc02ffc4f70d37d1ec2b712e41` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x36900` | 4256 | `9bc58c1f575894658e74e89e72c73939e5d271180c9778e827bba292cff9769b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x379B8` | 4256 | `1c1e57c1f4be790c006ed2d1162e23fbd011552c07f8ed85c2d42e6a5c595d7c` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x38A70` | 4256 | `c343c3ebc92c52e1864bb71e0cc7024d60d4f34509e096e28ee0c7c07ae9dbd1` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x39B28` | 4256 | `2cb0d8894c2c3c7e9100f34890b959f9e7131d07df15dade8c69770de9e61e6f` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x3ABE0` | 3520 | `2e46c77be1a0a8d027a002837454fc9bd0c33cc042137bc340caa244f45ac9f4` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x0` / `5b73b988444d4f561e228fa490823663549a8303d28d971e1c29167cd5db0533` | EFFECT_EPL /`2E0` | `0x3B9B8` | 3520 | `cd57f4d13dda25888605e998b1bf711a0b440610b56ac72ca5583653be421dce` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x33C98` | 3520 | `87ab6b176ab1dfb2925c39f978990e252a0e63599d4c99b335efbf2a8aa86b88` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x34A70` | 3520 | `26efd5b8a2faf0fe96672eef598461a4836c0abcfce3b9b64fd8c6f8aaaea7b4` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x35848` | 4256 | `1c45b72a09549da4b08b63bae09a0461f73053cc02ffc4f70d37d1ec2b712e41` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x36900` | 4256 | `9bc58c1f575894658e74e89e72c73939e5d271180c9778e827bba292cff9769b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x379B8` | 4256 | `1c1e57c1f4be790c006ed2d1162e23fbd011552c07f8ed85c2d42e6a5c595d7c` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x38A70` | 4256 | `c343c3ebc92c52e1864bb71e0cc7024d60d4f34509e096e28ee0c7c07ae9dbd1` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x39B28` | 4256 | `2cb0d8894c2c3c7e9100f34890b959f9e7131d07df15dade8c69770de9e61e6f` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x3ABE0` | 3520 | `2e46c77be1a0a8d027a002837454fc9bd0c33cc042137bc340caa244f45ac9f4` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x0` / `636c4614c071367529dbeace7c25834659618bb0acd48413dfa2d2ac9798a595` | EFFECT_EPL /`2E0` | `0x3B9B8` | 3520 | `cd57f4d13dda25888605e998b1bf711a0b440610b56ac72ca5583653be421dce` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x33FB8` | 3520 | `87ab6b176ab1dfb2925c39f978990e252a0e63599d4c99b335efbf2a8aa86b88` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x34D90` | 3520 | `26efd5b8a2faf0fe96672eef598461a4836c0abcfce3b9b64fd8c6f8aaaea7b4` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x35B68` | 4256 | `1c45b72a09549da4b08b63bae09a0461f73053cc02ffc4f70d37d1ec2b712e41` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x36C20` | 4256 | `9bc58c1f575894658e74e89e72c73939e5d271180c9778e827bba292cff9769b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x37CD8` | 4256 | `1c1e57c1f4be790c006ed2d1162e23fbd011552c07f8ed85c2d42e6a5c595d7c` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x38D90` | 4256 | `c343c3ebc92c52e1864bb71e0cc7024d60d4f34509e096e28ee0c7c07ae9dbd1` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x39E48` | 4256 | `2cb0d8894c2c3c7e9100f34890b959f9e7131d07df15dade8c69770de9e61e6f` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x3AF00` | 3520 | `2e46c77be1a0a8d027a002837454fc9bd0c33cc042137bc340caa244f45ac9f4` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x0` / `1fe9b6b01a278e6f3c2e50e51c6e465adc8d36cfd3f2edacf8c59cbb48576be8` | EFFECT_EPL /`2E0` | `0x3BCD8` | 3520 | `cd57f4d13dda25888605e998b1bf711a0b440610b56ac72ca5583653be421dce` |
| standalone-AMD | `data.cpk::model/pack/em055.pac::em055.AMD` | `0x0` / `6d51aadc1714dc6fecd2984ddbd5d3da8aacc64c35802f9f7df454bc4c1d4db9` | EFFECT_EPL /`2E0` | `0x14EE8` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em055.pac::em055.AMD` | `0x0` / `6d51aadc1714dc6fecd2984ddbd5d3da8aacc64c35802f9f7df454bc4c1d4db9` | EFFECT_EPL /`2E2` | `0xBF18` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em055.pac::em055.AMD` | `0x0` / `6d51aadc1714dc6fecd2984ddbd5d3da8aacc64c35802f9f7df454bc4c1d4db9` | EFFECT_EPL /`2E2` | `0xC1D0` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2DBD8` | 288 | `4f05a4ebd909e07cefaec452de5cf3a8e8edbc3b24cb70bed6799807afacb118` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2DD10` | 288 | `960b0c7585dba17ade5048d52cfb0f1eb733b4c6221e3da558d01388ddfb820d` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2DE48` | 288 | `8aafc77c224abd3e2efb0ed0f3e352b409669a81d573eb84ca06622fe1292f49` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2DF80` | 288 | `3e5f06f1886506ba5ab136ee5fc610a7d19204bbfed3d8007a97a5a1809b5cf4` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2E4D0` | 288 | `3d73d8721b124c156980f113690794d2d2d9bfbce15a7156c6ee1bc489e07829` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2E608` | 288 | `1991deda2c1b01310f4f270c55a05e8cd0c1590dfc2d4118d14d7d498acc0bde` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2E740` | 288 | `42105bb487d7afccffc702c072f5fd15658006ad74837b096f8007cd1c5b2e20` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2E878` | 288 | `7b031c0911ebe2230935c69540854f0b2793d592dbe4a905af0270f028c1b14f` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2E9B0` | 288 | `2ec2bf109d014dc355468dd6143f0752535267d58b9d92ad79733b5281662e37` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2EAE8` | 288 | `712a857b6d131bd0230e654f73a75f27ea4e4c7a807bca5743404d652c7f74da` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2F038` | 288 | `a226ee312b88a526fb5d127e3ec9ed50018c050b8aca4b381abac245def54745` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_ADDMOT /`2E4` | `0x2F170` | 288 | `f48d10f34808669ad1dff91dac310b134eaed5065deb1b0249d6a393d68d475a` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_EPL /`2E0` | `0x2E0B8` | 1024 | `a0cd5060ce394b8f0719d035ddb131051ab093e29685a8f313b6882bbee7a3f6` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x0` / `1dc686c635b5465e67a487d66985cccf5224e746528461b6bb2042fda76887fe` | EFFECT_EPL /`2E0` | `0x2EC20` | 1024 | `c150b4ad0b8b43356537d5985668a1e4d9737d3056c7f12120c1e2f2f2fe89ac` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2E078` | 288 | `d1f1596952ac7ec0dc7e13f24dcb57d88bb9eb9f0918407e2e1477a5d80294c4` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2E1B0` | 288 | `a459a40f2bf1107f29161e3fba095b7b1a1922e428ba7422507e53708425ee22` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2E2E8` | 288 | `ef34a1163570161de824daf4ebc9639a5668e69f360f38086e5b0754fc677537` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2E420` | 288 | `7f9fd26eb8d3d00bc131da24cc0042a4dcbf0308c362304972c351758e3360f8` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2E970` | 288 | `c3924b63a5293fd5c8263d779477d6a0dabaeacca84d2a1c511f0a15d916e724` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2EAA8` | 288 | `bcdf8960c0097ccf1a0b72d1a75063d4b227663362e9ca0d4150efb8d3ea1b63` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2EBE0` | 288 | `f9a609134f66af480a0f89fd0d6eb97810633ed1d96028698d5132fa583c3b33` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2ED18` | 288 | `d96c649eefaf35eabe1fa1cc8a7604a9ee8361154a0132b730db2ca907c29e5f` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2EE50` | 288 | `58389f56a11713ff065b6fa5720b319149b699e57fc0fd3c042df99dcb487420` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2EF88` | 288 | `975e8957192c1ff35dc33eb046e4d21831df9cb65d78f6b6c0859e00e80f3505` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2F4D8` | 288 | `81c9c1916693684e0615cac01b09e6ce5aefd622d073830d06cfddaf6c99c38d` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_ADDMOT /`2E4` | `0x2F610` | 288 | `ce95bda4fb6c21fc56383cd5adf64a05a8eb1d404d07918b9d557cf839424a01` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_EPL /`2E0` | `0x2E558` | 1024 | `a0cd5060ce394b8f0719d035ddb131051ab093e29685a8f313b6882bbee7a3f6` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x0` / `53ebb7daa3da6ffc55f4353a3b01a0956cc8fdf238159a045efff083663c123a` | EFFECT_EPL /`2E0` | `0x2F0C0` | 1024 | `c150b4ad0b8b43356537d5985668a1e4d9737d3056c7f12120c1e2f2f2fe89ac` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x30978` | 288 | `d1f1596952ac7ec0dc7e13f24dcb57d88bb9eb9f0918407e2e1477a5d80294c4` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x30AB0` | 288 | `a459a40f2bf1107f29161e3fba095b7b1a1922e428ba7422507e53708425ee22` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x30BE8` | 288 | `ef34a1163570161de824daf4ebc9639a5668e69f360f38086e5b0754fc677537` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x30D20` | 288 | `7f9fd26eb8d3d00bc131da24cc0042a4dcbf0308c362304972c351758e3360f8` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x31270` | 288 | `c3924b63a5293fd5c8263d779477d6a0dabaeacca84d2a1c511f0a15d916e724` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x313A8` | 288 | `bcdf8960c0097ccf1a0b72d1a75063d4b227663362e9ca0d4150efb8d3ea1b63` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x314E0` | 288 | `f9a609134f66af480a0f89fd0d6eb97810633ed1d96028698d5132fa583c3b33` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x31618` | 288 | `d96c649eefaf35eabe1fa1cc8a7604a9ee8361154a0132b730db2ca907c29e5f` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x31750` | 288 | `58389f56a11713ff065b6fa5720b319149b699e57fc0fd3c042df99dcb487420` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x31888` | 288 | `975e8957192c1ff35dc33eb046e4d21831df9cb65d78f6b6c0859e00e80f3505` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x31DD8` | 288 | `81c9c1916693684e0615cac01b09e6ce5aefd622d073830d06cfddaf6c99c38d` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_ADDMOT /`2E4` | `0x31F10` | 288 | `ce95bda4fb6c21fc56383cd5adf64a05a8eb1d404d07918b9d557cf839424a01` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_EPL /`2E0` | `0x30E58` | 1024 | `a0cd5060ce394b8f0719d035ddb131051ab093e29685a8f313b6882bbee7a3f6` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x0` / `6f770ca657cfe9c3e31a5b618f2b97f92c90e945745754225552c4368a8f777d` | EFFECT_EPL /`2E0` | `0x319C0` | 1024 | `c150b4ad0b8b43356537d5985668a1e4d9737d3056c7f12120c1e2f2f2fe89ac` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2D9B8` | 288 | `4f05a4ebd909e07cefaec452de5cf3a8e8edbc3b24cb70bed6799807afacb118` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2DAF0` | 288 | `960b0c7585dba17ade5048d52cfb0f1eb733b4c6221e3da558d01388ddfb820d` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2DC28` | 288 | `8aafc77c224abd3e2efb0ed0f3e352b409669a81d573eb84ca06622fe1292f49` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2DD60` | 288 | `3e5f06f1886506ba5ab136ee5fc610a7d19204bbfed3d8007a97a5a1809b5cf4` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2E2B0` | 288 | `3d73d8721b124c156980f113690794d2d2d9bfbce15a7156c6ee1bc489e07829` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2E3E8` | 288 | `1991deda2c1b01310f4f270c55a05e8cd0c1590dfc2d4118d14d7d498acc0bde` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2E520` | 288 | `42105bb487d7afccffc702c072f5fd15658006ad74837b096f8007cd1c5b2e20` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2E658` | 288 | `7b031c0911ebe2230935c69540854f0b2793d592dbe4a905af0270f028c1b14f` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2E790` | 288 | `2ec2bf109d014dc355468dd6143f0752535267d58b9d92ad79733b5281662e37` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2E8C8` | 288 | `712a857b6d131bd0230e654f73a75f27ea4e4c7a807bca5743404d652c7f74da` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2EE18` | 288 | `a226ee312b88a526fb5d127e3ec9ed50018c050b8aca4b381abac245def54745` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_ADDMOT /`2E4` | `0x2EF50` | 288 | `f48d10f34808669ad1dff91dac310b134eaed5065deb1b0249d6a393d68d475a` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_EPL /`2E0` | `0x2DE98` | 1024 | `a0cd5060ce394b8f0719d035ddb131051ab093e29685a8f313b6882bbee7a3f6` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x0` / `2baa44418fcce0a3f383994df441756da7c450f12e5a802241ccf829c33e0ca5` | EFFECT_EPL /`2E0` | `0x2EA00` | 1024 | `c150b4ad0b8b43356537d5985668a1e4d9737d3056c7f12120c1e2f2f2fe89ac` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2E318` | 288 | `d1f1596952ac7ec0dc7e13f24dcb57d88bb9eb9f0918407e2e1477a5d80294c4` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2E450` | 288 | `a459a40f2bf1107f29161e3fba095b7b1a1922e428ba7422507e53708425ee22` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2E588` | 288 | `ef34a1163570161de824daf4ebc9639a5668e69f360f38086e5b0754fc677537` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2E6C0` | 288 | `7f9fd26eb8d3d00bc131da24cc0042a4dcbf0308c362304972c351758e3360f8` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2EC10` | 288 | `c3924b63a5293fd5c8263d779477d6a0dabaeacca84d2a1c511f0a15d916e724` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2ED48` | 288 | `bcdf8960c0097ccf1a0b72d1a75063d4b227663362e9ca0d4150efb8d3ea1b63` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2EE80` | 288 | `f9a609134f66af480a0f89fd0d6eb97810633ed1d96028698d5132fa583c3b33` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2EFB8` | 288 | `d96c649eefaf35eabe1fa1cc8a7604a9ee8361154a0132b730db2ca907c29e5f` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2F0F0` | 288 | `58389f56a11713ff065b6fa5720b319149b699e57fc0fd3c042df99dcb487420` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2F228` | 288 | `975e8957192c1ff35dc33eb046e4d21831df9cb65d78f6b6c0859e00e80f3505` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2F778` | 288 | `81c9c1916693684e0615cac01b09e6ce5aefd622d073830d06cfddaf6c99c38d` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_ADDMOT /`2E4` | `0x2F8B0` | 288 | `ce95bda4fb6c21fc56383cd5adf64a05a8eb1d404d07918b9d557cf839424a01` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_EPL /`2E0` | `0x2E7F8` | 1024 | `a0cd5060ce394b8f0719d035ddb131051ab093e29685a8f313b6882bbee7a3f6` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x0` / `35de5c95eca5a8c554dc04e4e713be59c2a8b7f03f52db25a8084aef56833524` | EFFECT_EPL /`2E0` | `0x2F360` | 1024 | `c150b4ad0b8b43356537d5985668a1e4d9737d3056c7f12120c1e2f2f2fe89ac` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac::em06A.AMD` | `0x0` / `acf568916b5702507c78a2eaa9457d72530cd22253651f3ebda4f4154ea55239` | EFFECT_EPL /`2E0` | `0x14CC8` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac::em06A.AMD` | `0x0` / `acf568916b5702507c78a2eaa9457d72530cd22253651f3ebda4f4154ea55239` | EFFECT_EPL /`2E2` | `0xBCF8` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac::em06A.AMD` | `0x0` / `acf568916b5702507c78a2eaa9457d72530cd22253651f3ebda4f4154ea55239` | EFFECT_EPL /`2E2` | `0x14A10` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em06C.pac::em06C.AMD` | `0x0` / `9d24b3e449a847c823bdd09cc76d08c6ab05f93ca9892c806cf7e22677c03b79` | EFFECT_TRACK /`2E3` | `0x457B8` | 128 | `fa547148fbdbc52ed76404175e293b15bbeaa147e6306938ffd9a72fe2bf01ac` |
| standalone-AMD | `data.cpk::model/pack/em06D.pac::em06D.AMD` | `0x0` / `c4ca4796020e0a8f9684e73c95adb5bcb4b7015016c9dbd9e6325e2555453094` | EFFECT_TRACK /`2E3` | `0x43FF8` | 128 | `1e46452938d32b801cf580ae7b9c1add28e9e30ac735805233e88878af54dfcd` |
| standalone-AMD | `data.cpk::model/pack/em06E.pac::em06E.AMD` | `0x0` / `05234b9abf2a2ccf79bce1751a2332cbba48892c0f0f3f563d668a05d64d236e` | EFFECT_TRACK /`2E3` | `0x421B8` | 128 | `d9177d05122ff3ce970a0519c0fdd8f2d7cea79b4e27dc3b188121c8b2764ff9` |
| standalone-AMD | `data.cpk::model/pack/em06F.pac::em06F.AMD` | `0x0` / `5d4e80be5f039ef4e9cacb903f62f3b45857ce2b08529219c959414955aa006b` | EFFECT_TRACK /`2E3` | `0x434D8` | 128 | `f7dda673100e1cc1f537e40631bd83a56bddd5113ff999f8a43fdfc921196d4d` |
| standalone-AMD | `data.cpk::model/pack/em080.pac::em080.AMD` | `0x0` / `18d8582f13301bad003bd640eb02ddc5794de32e3093ae6ca3d045b362b0d259` | EFFECT_EPL /`2E0` | `0x15768` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em080.pac::em080.AMD` | `0x0` / `18d8582f13301bad003bd640eb02ddc5794de32e3093ae6ca3d045b362b0d259` | EFFECT_EPL /`2E2` | `0xC798` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em080.pac::em080.AMD` | `0x0` / `18d8582f13301bad003bd640eb02ddc5794de32e3093ae6ca3d045b362b0d259` | EFFECT_EPL /`2E2` | `0x154B0` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em084.pac::em084.AMD` | `0x0` / `8f0f4dab400d1e0cad8ea395f7e7c5bc1011979aa428f36b271c71f1379cd23a` | EFFECT_EPL /`2E2` | `0x2C538` | 1184 | `7d1b4c51a24af384f40454b846d44a77f0439a4b5d8a03e32094b3ec1f2b48e5` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x0` / `df4af507f3dc8ddcd7e486b604775a272b7ffca9f43d6b557e9ea2dcd344cb59` | EFFECT_EPL /`2E0` | `0x39D58` | 3520 | `ddcf5b6804afdcd7c620e6a1a251d38a37c106c1bb68741555443796f6985388` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x0` / `df4af507f3dc8ddcd7e486b604775a272b7ffca9f43d6b557e9ea2dcd344cb59` | EFFECT_EPL /`2E0` | `0x3AB30` | 672 | `7c878718cf9973d2c2f12e50a3b9ca6891387ebb071dbfc75e4f26fa7208bd6e` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x0` / `df4af507f3dc8ddcd7e486b604775a272b7ffca9f43d6b557e9ea2dcd344cb59` | EFFECT_EPL /`2E0` | `0x3ADE8` | 3520 | `3004e495d8a3b586feda5bb01628aa404784adb44268d23a8edf269dcd87b507` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x0` / `c1a68471813ac7c0afef87a6163ad9117c04cf44d93148f06ba2a18c48ab3b5c` | EFFECT_EPL /`2E0` | `0x40778` | 3520 | `ddcf5b6804afdcd7c620e6a1a251d38a37c106c1bb68741555443796f6985388` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x0` / `c1a68471813ac7c0afef87a6163ad9117c04cf44d93148f06ba2a18c48ab3b5c` | EFFECT_EPL /`2E0` | `0x41550` | 672 | `7c878718cf9973d2c2f12e50a3b9ca6891387ebb071dbfc75e4f26fa7208bd6e` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x0` / `c1a68471813ac7c0afef87a6163ad9117c04cf44d93148f06ba2a18c48ab3b5c` | EFFECT_EPL /`2E0` | `0x41808` | 3520 | `3004e495d8a3b586feda5bb01628aa404784adb44268d23a8edf269dcd87b507` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x0` / `49d342fca14ac6859cc6a92a176861bac0b87da987176068ed294f943a0f4af5` | EFFECT_EPL /`2E0` | `0x40778` | 3520 | `ddcf5b6804afdcd7c620e6a1a251d38a37c106c1bb68741555443796f6985388` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x0` / `49d342fca14ac6859cc6a92a176861bac0b87da987176068ed294f943a0f4af5` | EFFECT_EPL /`2E0` | `0x41550` | 672 | `7c878718cf9973d2c2f12e50a3b9ca6891387ebb071dbfc75e4f26fa7208bd6e` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x0` / `49d342fca14ac6859cc6a92a176861bac0b87da987176068ed294f943a0f4af5` | EFFECT_EPL /`2E0` | `0x41808` | 3520 | `3004e495d8a3b586feda5bb01628aa404784adb44268d23a8edf269dcd87b507` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x0` / `3167d3c8347f597c7ffb705e55de3b80f3f60bbe47cd83d6c9754906e2fc7d01` | EFFECT_EPL /`2E0` | `0x42318` | 3520 | `ddcf5b6804afdcd7c620e6a1a251d38a37c106c1bb68741555443796f6985388` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x0` / `3167d3c8347f597c7ffb705e55de3b80f3f60bbe47cd83d6c9754906e2fc7d01` | EFFECT_EPL /`2E0` | `0x430F0` | 672 | `7c878718cf9973d2c2f12e50a3b9ca6891387ebb071dbfc75e4f26fa7208bd6e` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x0` / `3167d3c8347f597c7ffb705e55de3b80f3f60bbe47cd83d6c9754906e2fc7d01` | EFFECT_EPL /`2E0` | `0x433A8` | 3520 | `3004e495d8a3b586feda5bb01628aa404784adb44268d23a8edf269dcd87b507` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x0` / `e92e0d060b488fc20cc35a72f6c0627889ce796510bc5a1bd6691725d51d1090` | EFFECT_EPL /`2E0` | `0x40B58` | 3520 | `ddcf5b6804afdcd7c620e6a1a251d38a37c106c1bb68741555443796f6985388` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x0` / `e92e0d060b488fc20cc35a72f6c0627889ce796510bc5a1bd6691725d51d1090` | EFFECT_EPL /`2E0` | `0x41930` | 672 | `7c878718cf9973d2c2f12e50a3b9ca6891387ebb071dbfc75e4f26fa7208bd6e` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x0` / `e92e0d060b488fc20cc35a72f6c0627889ce796510bc5a1bd6691725d51d1090` | EFFECT_EPL /`2E0` | `0x41BE8` | 3520 | `3004e495d8a3b586feda5bb01628aa404784adb44268d23a8edf269dcd87b507` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x0` / `0ae222ef989e6b15237e063cd510d9bba28075914bfc783adc0b78e926066f9d` | EFFECT_EPL /`2E0` | `0x40F58` | 3520 | `ddcf5b6804afdcd7c620e6a1a251d38a37c106c1bb68741555443796f6985388` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x0` / `0ae222ef989e6b15237e063cd510d9bba28075914bfc783adc0b78e926066f9d` | EFFECT_EPL /`2E0` | `0x41D30` | 672 | `7c878718cf9973d2c2f12e50a3b9ca6891387ebb071dbfc75e4f26fa7208bd6e` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x0` / `0ae222ef989e6b15237e063cd510d9bba28075914bfc783adc0b78e926066f9d` | EFFECT_EPL /`2E0` | `0x41FE8` | 3520 | `3004e495d8a3b586feda5bb01628aa404784adb44268d23a8edf269dcd87b507` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x0` / `15a4c3e2e26b7038eb514b303d729a51a46b8cf4d9706640ee81b77a38722c3e` | EFFECT_EPL /`2E0` | `0x33E18` | 3520 | `9e020583165cd927d831f12222947efa418ae21d304b59b23566dfbbb91ac3c1` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x0` / `15a4c3e2e26b7038eb514b303d729a51a46b8cf4d9706640ee81b77a38722c3e` | EFFECT_EPL /`2E0` | `0x34BF0` | 3520 | `b5e5ee9164c8b899660d28270bdb75756566fc93802966a34ee74f63349ed91a` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x0` / `15a4c3e2e26b7038eb514b303d729a51a46b8cf4d9706640ee81b77a38722c3e` | EFFECT_EPL /`2E0` | `0x359C8` | 3520 | `f2ee675ee47e1b502682a44c6cf54ccbb410a1e575944834e8e4f3e3d7b21c88` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x0` / `dc9a43d6b69ace826c00acc1c5877796d96f71e312c5174c9f0b4498a15bdeef` | EFFECT_EPL /`2E0` | `0x401D8` | 3520 | `9e020583165cd927d831f12222947efa418ae21d304b59b23566dfbbb91ac3c1` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x0` / `dc9a43d6b69ace826c00acc1c5877796d96f71e312c5174c9f0b4498a15bdeef` | EFFECT_EPL /`2E0` | `0x40FB0` | 3520 | `b5e5ee9164c8b899660d28270bdb75756566fc93802966a34ee74f63349ed91a` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x0` / `dc9a43d6b69ace826c00acc1c5877796d96f71e312c5174c9f0b4498a15bdeef` | EFFECT_EPL /`2E0` | `0x41D88` | 3520 | `f2ee675ee47e1b502682a44c6cf54ccbb410a1e575944834e8e4f3e3d7b21c88` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x0` / `c77ffba152e56b3b046f026a8739b3355b81637edbd485a94cf642a5af07d78e` | EFFECT_EPL /`2E0` | `0x3D438` | 3520 | `fdd29ac9eb00b1e551ec7cc98ada6a193e675b84270af671cb2d36add35fc051` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x0` / `c77ffba152e56b3b046f026a8739b3355b81637edbd485a94cf642a5af07d78e` | EFFECT_EPL /`2E0` | `0x3E210` | 3520 | `03097da4fd27ac6d86568a908ef7e6c9dcdfbe9bcd03425ab1f9b509ca5909ba` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x0` / `c77ffba152e56b3b046f026a8739b3355b81637edbd485a94cf642a5af07d78e` | EFFECT_EPL /`2E0` | `0x3EFE8` | 3520 | `6f7a977a819846376de5a573c6ccdbb4ea1b9687cd100a77c780aa9b86548da2` |
| standalone-AMD | `data.cpk::model/pack/em096.pac::em096.AMD` | `0x0` / `c558b3bf81933c3d013e29c83a95bf7971cf18f3d42fc644c6c7d0622afd490d` | EFFECT_EPL /`2E0` | `0x16448` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em096.pac::em096.AMD` | `0x0` / `c558b3bf81933c3d013e29c83a95bf7971cf18f3d42fc644c6c7d0622afd490d` | EFFECT_EPL /`2E2` | `0xD478` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em096.pac::em096.AMD` | `0x0` / `c558b3bf81933c3d013e29c83a95bf7971cf18f3d42fc644c6c7d0622afd490d` | EFFECT_EPL /`2E2` | `0x16190` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em0A1.pac::em0A1.AMD` | `0x0` / `4d87d9335e3fc1a70d1f32ddbde7ac75e2ca6fbe62376086d08b2fe8abcb9f62` | EFFECT_TRACK /`2E3` | `0x5B4F8` | 128 | `5981658ce88be981f47b0220384507bd6aecfdfc6a61cfd654146e734e2b9737` |
| standalone-AMD | `data.cpk::model/pack/em0A1.pac::em0A1.AMD` | `0x0` / `4d87d9335e3fc1a70d1f32ddbde7ac75e2ca6fbe62376086d08b2fe8abcb9f62` | EFFECT_TRACK /`2E3` | `0x5B590` | 128 | `140f709d11c0c156f7e672f4f45b3bbd0ac9e738a38af4484ce2a9d13d81dce8` |
| standalone-AMD | `data.cpk::model/pack/em0A2.pac::em0A2.AMD` | `0x0` / `d66bd762e22bf72b800b8b25874a6af5f20f4baaa55979cb4ef6bd79630e6a71` | EFFECT_TRACK /`2E3` | `0x5D778` | 128 | `7ac1a233b6f3f3cc1cb10d7b6129cbf359f7e83e8ea1b6476347a9449fd4704d` |
| standalone-AMD | `data.cpk::model/pack/em0A2.pac::em0A2.AMD` | `0x0` / `d66bd762e22bf72b800b8b25874a6af5f20f4baaa55979cb4ef6bd79630e6a71` | EFFECT_TRACK /`2E3` | `0x5D810` | 128 | `091c5159d14b6f19ec44bdf091650a56c98fabe8f8aafc628b65c6f527d93753` |
| standalone-AMD | `data.cpk::model/pack/em0A3.pac::em0A3.AMD` | `0x0` / `85e436108b6c2a14e6098f0bf69fb62f2f7caf7a0a38905816ed90a6229fc024` | EFFECT_TRACK /`2E3` | `0x5D6F8` | 128 | `ba35bf742945794b7845e04c915bcda24c464f5263a2fa20ae4b592fee825433` |
| standalone-AMD | `data.cpk::model/pack/em0A3.pac::em0A3.AMD` | `0x0` / `85e436108b6c2a14e6098f0bf69fb62f2f7caf7a0a38905816ed90a6229fc024` | EFFECT_TRACK /`2E3` | `0x5D790` | 128 | `13f1ae630baab7ac8b737cd1c8c70906d1565c16113d017b98d66c1ef0fd5b7d` |
| standalone-AMD | `data.cpk::model/pack/em0A4.pac::em0A4.AMD` | `0x0` / `ae9e90823d01edb303112f979f342c4b0d14d42ad14cf792487a29de50f7f129` | EFFECT_TRACK /`2E3` | `0x605F8` | 128 | `a897a15ee8b5ec814aef5d7578db3724bfb91a60b35e008a01406532e73cdcc0` |
| standalone-AMD | `data.cpk::model/pack/em0A4.pac::em0A4.AMD` | `0x0` / `ae9e90823d01edb303112f979f342c4b0d14d42ad14cf792487a29de50f7f129` | EFFECT_TRACK /`2E3` | `0x60690` | 128 | `5820877d0a3834aee39d205cc59452170e87fe92f63f75ff2a54a732cfe2e151` |
| standalone-AMD | `data.cpk::model/pack/em0A5.pac::em0A5.AMD` | `0x0` / `c9f003efe0a0097026211b04c3482228d43c10b1932cb5442dd4b68d36739d61` | EFFECT_TRACK /`2E3` | `0x5FCF8` | 128 | `4b766437b6554a588ec11a4763962775b5a184ab3f1e8074ff48675e48577b66` |
| standalone-AMD | `data.cpk::model/pack/em0A5.pac::em0A5.AMD` | `0x0` / `c9f003efe0a0097026211b04c3482228d43c10b1932cb5442dd4b68d36739d61` | EFFECT_TRACK /`2E3` | `0x5FD90` | 128 | `b848d8205f311ebe81ccc78359b696a744063fd08c62bf9756c9729000cec2d0` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac::em0AC.AMD` | `0x0` / `fbf4e95bd6028d0d5cd19f965e4e16d0c5e555ea884f339e114633d8649ad64e` | EFFECT_EPL /`2E0` | `0x155E8` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac::em0AC.AMD` | `0x0` / `fbf4e95bd6028d0d5cd19f965e4e16d0c5e555ea884f339e114633d8649ad64e` | EFFECT_EPL /`2E2` | `0xC618` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac::em0AC.AMD` | `0x0` / `fbf4e95bd6028d0d5cd19f965e4e16d0c5e555ea884f339e114633d8649ad64e` | EFFECT_EPL /`2E2` | `0xC8D0` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em0AE.pac::em0AE.AMD` | `0x0` / `f9abd86d005ae35f6d122e9fe660a9c9f766ee65fc23ce430c12f1a8bee4f5f6` | EFFECT_EPL /`2E2` | `0x54BF8` | 1536 | `37b751b165f26de4073aaeb5ddc0daa195c4dffa1a30edbd5ed63c30ce7445e3` |
| standalone-AMD | `data.cpk::model/pack/em0AF.pac::em0AF.AMD` | `0x0` / `93c2bb9df1e9eaf1729ca93c43f2005da4bc327bff5162c8f7a6bec8baedb002` | EFFECT_EPL /`2E2` | `0x54BF8` | 1536 | `43d05c915528c4eda7848663ded1cedb6121e72dc0124872aab0c26a35bc8995` |
| standalone-AMD | `data.cpk::model/pack/em0B0.pac::em0B0.AMD` | `0x0` / `f23ce70399a4ac8c0ed2f2a04b053536c6df42ea0ed4137ab7089213bb874c03` | EFFECT_EPL /`2E2` | `0x54BF8` | 1536 | `e4896edd3c73802f64d5a90009d6a84c29b755f49e14ddd2a9cb7415295b7bd3` |
| standalone-AMD | `data.cpk::model/pack/em0B1.pac::em0B1.AMD` | `0x0` / `b9d9ddba8775d6308349614c7e7e354a117ceca93977330b35f742893b733dbf` | EFFECT_EPL /`2E2` | `0x54DB8` | 1536 | `6164a42f3b5a6da1b312ccad1cf26e5ef06946afbd1118701214bdd51d0192f1` |
| standalone-AMD | `data.cpk::model/pack/em0B2.pac::em0B2.AMD` | `0x0` / `fdb956b104ff1173baf1cc6d53ae5aa3a900949880017250d26e47ee974e75ef` | EFFECT_EPL /`2E2` | `0x4C998` | 1536 | `d3cc7058974141f43c89962a921430b0757db249afda84bdd8f2fee68d0e9bd2` |
| standalone-AMD | `data.cpk::model/pack/em0B3.pac::em0B3.AMD` | `0x0` / `97a1b83b573fc574c0dd19d6287bdab06f458d036fbadddfffef7b72cdf7de31` | EFFECT_EPL /`2E2` | `0x4EF78` | 1536 | `d3cc7058974141f43c89962a921430b0757db249afda84bdd8f2fee68d0e9bd2` |
| standalone-AMD | `data.cpk::model/pack/em0B4.pac::em0B4.AMD` | `0x0` / `979088945561128749ec9bfaa3b216fbe29994fe4df1c0710e8308685ef30f16` | EFFECT_EPL /`2E2` | `0x4DDD8` | 1536 | `d3cc7058974141f43c89962a921430b0757db249afda84bdd8f2fee68d0e9bd2` |
| standalone-AMD | `data.cpk::model/pack/em0B5.pac::em0B5.AMD` | `0x0` / `fbfb1e8ebb14ece449ae55654caf11052b5de11217e4d2562063dc054cc7ed28` | EFFECT_EPL /`2E2` | `0x61E98` | 1536 | `d3cc7058974141f43c89962a921430b0757db249afda84bdd8f2fee68d0e9bd2` |
| standalone-AMD | `data.cpk::model/pack/em0B6.pac::em0B6.AMD` | `0x0` / `a647a77fc228e8bef29da6cb8ea8b694df6ddc1602d313b58ff4d6692b0d8a2d` | EFFECT_EPL /`2E2` | `0x61C38` | 1536 | `d3cc7058974141f43c89962a921430b0757db249afda84bdd8f2fee68d0e9bd2` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac::em0C1.AMD` | `0x0` / `39504710b92deb226d2d239d20ea7b58ca2a472acd4b728b1f6bfc29a520b9ec` | EFFECT_EPL /`2E0` | `0x15788` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac::em0C1.AMD` | `0x0` / `39504710b92deb226d2d239d20ea7b58ca2a472acd4b728b1f6bfc29a520b9ec` | EFFECT_EPL /`2E2` | `0xC7B8` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac::em0C1.AMD` | `0x0` / `39504710b92deb226d2d239d20ea7b58ca2a472acd4b728b1f6bfc29a520b9ec` | EFFECT_EPL /`2E2` | `0xCA70` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac::em0D5.AMD` | `0x0` / `d35aa87c9c733b284a9024fdad27ce7c170023882787f093c07f9d7363608695` | EFFECT_EPL /`2E0` | `0x14968` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac::em0D5.AMD` | `0x0` / `d35aa87c9c733b284a9024fdad27ce7c170023882787f093c07f9d7363608695` | EFFECT_EPL /`2E2` | `0xB998` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac::em0D5.AMD` | `0x0` / `d35aa87c9c733b284a9024fdad27ce7c170023882787f093c07f9d7363608695` | EFFECT_EPL /`2E2` | `0xBC50` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em0D9.pac::em0D9.AMD` | `0x0` / `f905ed8703f706ff18eba9014af5bad300e122b3b12f3082b8f2164daa03e4d5` | EFFECT_EPL /`2E2` | `0x2BD78` | 608 | `7bdeb0fca93bd6dabcd2edf398614b0520aa97b03fe3012b64a5568b6a6559ae` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac::em0E9.AMD` | `0x0` / `6f80441126ad3ae055c93f6aa811d4d86f2d4bd00fe35754ae9de10bb834c2ff` | EFFECT_EPL /`2E0` | `0x162C8` | 36096 | `239306fb868f44dc735214c1179c2883e83f3153d9dfd0c5d6e691c1d511914b` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac::em0E9.AMD` | `0x0` / `6f80441126ad3ae055c93f6aa811d4d86f2d4bd00fe35754ae9de10bb834c2ff` | EFFECT_EPL /`2E2` | `0xD2F8` | 672 | `86daf21dcd61e0069ccdda2ba51849ff56a2fcd45436a4b887f42dbb8a0719e6` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac::em0E9.AMD` | `0x0` / `6f80441126ad3ae055c93f6aa811d4d86f2d4bd00fe35754ae9de10bb834c2ff` | EFFECT_EPL /`2E2` | `0xD5B0` | 36096 | `28b2f7666b69bc3369aeb27eda55d4a60384c1a410bbd35c9a693d74d215fa85` |
| standalone-AMD | `data.cpk::model/pack/em102.pac::em102.AMD` | `0x0` / `c810506bb70b3de5bf1bd1f248e4379bc5631af38b2201a601d250d77feb9df2` | EFFECT_EPL /`2E2` | `0x14C098` | 18496 | `6c22b818cbe5acc9896879ad0482fe2df47004da516c2452a561c26eb6b8cae4` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x0` / `d8072f7ccef1f9f6c86ad242d1de2727a171094a86c79fd1d418482433fb474a` | EFFECT_EPL /`2E0` | `0x792B8` | 20352 | `42d7fc192b95855fb41eb88ee99da69d7f6806057147c9209f70cd5c60bec2eb` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x0` / `d8072f7ccef1f9f6c86ad242d1de2727a171094a86c79fd1d418482433fb474a` | EFFECT_EPL /`2E0` | `0x7E250` | 11424 | `3d786f1802c821a90b54b36d54106e0297bd722a241e74b433dac0930c037e51` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x0` / `d8072f7ccef1f9f6c86ad242d1de2727a171094a86c79fd1d418482433fb474a` | EFFECT_EPL /`2E0` | `0x80F08` | 26880 | `58fd03b51aa8814626edab92272e6e821b8ebfa1e704a2f5c11f95656b3b6457` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x0` / `d8072f7ccef1f9f6c86ad242d1de2727a171094a86c79fd1d418482433fb474a` | EFFECT_EPL /`2E0` | `0x87820` | 26880 | `7a75d29afc0ce0bceadf5867eed4c6ca6f5b3b44acf0df860c17b12d06934e36` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x0` / `d8072f7ccef1f9f6c86ad242d1de2727a171094a86c79fd1d418482433fb474a` | EFFECT_EPL /`2E0` | `0x8E138` | 26368 | `1ef204a6e50a622f6aed1fd58231b82abff7966579fd4622ba962399d454a04f` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5BEB8` | 160 | `f91d3e99a6a2d802cd7b62fce16655536582c0c6e13dcb1ab19eb851d88421ba` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5BF70` | 160 | `a202906db3ae17c38312257684dfe8e725e2ebc28c0916efed8c7e4abc527e19` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C028` | 160 | `fe1f2f9bd789523e38370b5ee208e77040278285291f604d57ef8ea2c3f982fd` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C0E0` | 160 | `4f869489a23fa49bb8f03d826883d94ea9f9a9e96c65a583eae20c3d528b3dda` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C198` | 160 | `fa2b0b7477ab304665e91f2c4de94c6aaa14d77e9dcd164d4077d8061709ca65` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C250` | 160 | `e1b2070795c3b55b7065a0052c85d8647ca10d01c7e4ff02008f06bc22499d81` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C308` | 160 | `694fdcca804bfd6e069cf88132d0ef78d89b7c3cd2fa16d3909b0595b17b489c` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C3C0` | 160 | `4620c22bcdc5dc1741ed16f67ae5c368ae94f20cb441ee5b0c3afd1d0ed40cca` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C478` | 160 | `933efc8fe9188ec741ce05b902300f8c6d4df4f869275fc1c75554f64a0e3352` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C530` | 160 | `b1a9d61beb63d3f3abd86c881cbd1357242bf39fdaed747dd467b3bc6c25b8a5` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C5E8` | 160 | `56ec399039de9ebf91e36651866610dd346f976937c9ec15ea1736ae37919336` |
| standalone-AMD | `data.cpk::model/pack/em106.pac::em106.AMD` | `0x0` / `3087d354dd6b49db589f2ac9576f9a72f660e1e19d663d5b45441b2ec92422b0` | EFFECT_ADDMOT /`2E4` | `0x5C6A0` | 160 | `350236ce980aee07ff2c8420fdfc0dd8dd3e6a59adb7253fb353f09800c11402` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEDC98` | 800 | `784f52ea7abad41962a2973e03ed7da86d24a84bb95967cc6fbce7fbfe779b59` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEDFD0` | 800 | `0d1e8b34defe7fae1157b787b0985852ce2c938cf0aefd794dbb10f7009539d0` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEE308` | 800 | `093b96fee47a1a74f79800617d4472df293f5ca9f4528cb546373d4630b13eb6` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEE640` | 800 | `35f0bc3ca4f4d7d1682fb6e88e7da3e8a670ec9fe85687e948f9965f6811d722` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEE978` | 800 | `c2ec3282eef2098ed2cb10e02d235b74fe01eb77b49dfb47cb5285d7c3fba73c` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEECB0` | 800 | `468eb62ddc5abeb1f7ae13f69aa6b640b5ea5aac94fc4216764c483fa06aee8b` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEEFE8` | 800 | `43a97ff6e4b5363bae681c50430297abfda98de332dcc3337796f8b4dfe91178` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEF320` | 800 | `4d4348435a05751098ed8ee9ffbf3ac37005384bf249fcb81f8a718f6e4d71ab` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEF658` | 800 | `fadba008ae057bbbac51f12e075f2966a2c4d131da4aa4d9b658a41d1ce3fb57` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEF990` | 800 | `240e4f323b38e7fe9b594acb51fc4d984c6d35fc83a0262a764f6d7731d69d4d` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xEFCC8` | 800 | `0f166c51a55132ac04ddb1f52b2e270558cae8b135614ee01b759c7ecdf18972` |
| standalone-AMD | `data.cpk::model/pack/em108.pac::em108.AMD` | `0x0` / `be0c82246ef49bef610242622d4072412ec353fddc22946b2038c1fdb90e5c3b` | EFFECT_ADDMOT /`2E4` | `0xF0000` | 800 | `d119e5059db5d232b3a8bcdbe95da009e7625ebc59f77d62dc32cf4fd2796b1a` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x61FD8` | 160 | `ccf5ece0a86451eee24a2ade2a00771fd37aadcb98c241409084cbc130c45b5a` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x62090` | 160 | `46b254be561c3fb511d42ba2846239f733e98bb829b9800807f2e87008bc7b8b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x62148` | 160 | `e0c5621dbf051d38451565ddc69f7076cadc5fa5a359abf03a520b39928059af` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x62200` | 160 | `974e3fbc61634de0daab06cca57bdda1b9054743e906715a695ff721058c7f07` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x622B8` | 160 | `3343586686bf0ee4c01b71ba55fa683066bf042dece8f45507f6a11d5e261f90` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x62370` | 160 | `bb84d9661f6a71ef8cbfa60cf1e4720ba56ec2edfaab543025495f37b2ea3a22` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x62428` | 160 | `b1172854519b38f7321ca7acb1ba725b7f0d57624fd27b204a176cc992c0b46a` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x624E0` | 160 | `4136705e941bb55df2e11235899e295e4cac02ed072323190a00e6a1591ede63` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x62598` | 160 | `a997636a3d3052ea0f46a94b09aa93c2f4413258c128855e374ee3d3ba4a2f1a` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x62650` | 160 | `37619e097f5ea56f3075859be559b55ef9459cde6d978f03bd6546a00c4cfb18` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x62708` | 160 | `8f92a90712caa6d9acfa507ffb7d854b1fbbe9bf57c43f12d35a2eae242037e2` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x65658` | 160 | `693a959fd48237a78edf2e9265d89464799eed4f5f44122c75d1b2871a827f95` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x68880` | 160 | `f135fc103816f6d7ee839c5d1a18b333721526330735a8efaa89622ab4bca100` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x68938` | 160 | `9f5c202a21bb808370332de54564ff383a69e8d97e1a9d8aeaed941f2aff20a4` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x6C5A8` | 160 | `6bcbce684eb9b38c39720adad5e67ab5259a4488814f337473f7c4f9ceee75b1` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_ADDMOT /`2E4` | `0x6C660` | 160 | `77fec8a11a1a5685a79e92f4d5c0447ad7326759766e1e998b26d636f36ec387` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_EPL /`2E0` | `0x627C0` | 11904 | `e41af92d09cda3c6b11311524cd3082bbd1296185013058816fbe3885cb30ca7` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_EPL /`2E0` | `0x65710` | 11936 | `b9a0e48a2429d29f9aa6f95e5ad0ff3b92e0afdeb100600e99ebc1795a606396` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_EPL /`2E0` | `0x685C8` | 672 | `28ce4d8acda4e6d0d7d9c2c14e3f367ca658cb967ea8566ee3c9f4df35aa57fc` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x0` / `739f48b22773990a45217dc2d98780503d0add75ec8735c37c2c57b1a579defe` | EFFECT_EPL /`2E0` | `0x689F0` | 15264 | `d0a3acc7026566f1c67fdc8fcccdc5165c3630bca1ad098d336abbec8f94b43f` |
| standalone-AMD | `data.cpk::model/pack/em112.pac::em112.AMD` | `0x0` / `57010426386e658b11e2de34427fd93dee419ccb8cb2697a62320b8c0255f848` | EFFECT_TRACK /`2E3` | `0xB71D8` | 3936 | `29a980684f1f8dc3529ab9e8ad6ebcb21d8fc8255785c3570dc308fa642b760a` |
| standalone-AMD | `data.cpk::model/pack/em113.pac::em113.AMD` | `0x0` / `9c9683705c15d77c442783bb08c10c9341aa5e3de5d9ced79d2e4888a68a3a5d` | EFFECT_ADDMOT /`2E4` | `0x241F8` | 416 | `d21f5f3c66e5b1de3d197f9daa5b9217d7d63bb1b75da31c57b5ff208ff9e5e2` |
| standalone-AMD | `data.cpk::model/pack/em113.pac::em113.AMD` | `0x0` / `9c9683705c15d77c442783bb08c10c9341aa5e3de5d9ced79d2e4888a68a3a5d` | EFFECT_ADDMOT /`2E4` | `0x243B0` | 416 | `a375cb87c80cda2c54722ef8cc56afa51e0a96f1b57b625173cd72317c893567` |
| standalone-AMD | `data.cpk::model/pack/em113.pac::em113.AMD` | `0x0` / `9c9683705c15d77c442783bb08c10c9341aa5e3de5d9ced79d2e4888a68a3a5d` | EFFECT_ADDMOT /`2E4` | `0x24568` | 416 | `eae209f1f0cb15215718f5f8ff8baaa8d93836763c8b3bccaec8f31bf3987533` |
| standalone-AMD | `data.cpk::model/pack/em113.pac::em113.AMD` | `0x0` / `9c9683705c15d77c442783bb08c10c9341aa5e3de5d9ced79d2e4888a68a3a5d` | EFFECT_ADDMOT /`2E4` | `0x24720` | 416 | `8e299cf3b9f9496770151a9ecc2f32a0308e58370824416c48e57a90dcbe8a77` |
| standalone-AMD | `data.cpk::model/pack/em113.pac::em113.AMD` | `0x0` / `9c9683705c15d77c442783bb08c10c9341aa5e3de5d9ced79d2e4888a68a3a5d` | EFFECT_ADDMOT /`2E4` | `0x248D8` | 416 | `7713f1b63b701c3a5c71f58506366a776485428828802e32f8a2eab844cd64e0` |
| standalone-AMD | `data.cpk::model/pack/em113.pac::em113.AMD` | `0x0` / `9c9683705c15d77c442783bb08c10c9341aa5e3de5d9ced79d2e4888a68a3a5d` | EFFECT_ADDMOT /`2E4` | `0x24A90` | 416 | `c480adfd971c13f3b60faff4325cce97be08ccff6d8f4d3d4a8a8b7430ac037f` |
| standalone-AMD | `data.cpk::model/pack/em113.pac::em113.AMD` | `0x0` / `9c9683705c15d77c442783bb08c10c9341aa5e3de5d9ced79d2e4888a68a3a5d` | EFFECT_ADDMOT /`2E4` | `0x24C48` | 416 | `294b93c53fb827f92696f0af9775f5cac99bb7c1251af2e5ffb3a637ff312a38` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x0` / `919069313478669187b811ac32c1e72f87254865617ac1aef54c18445264792d` | EFFECT_EPL /`2E0` | `0xEA670` | 47648 | `7d38fe90c941c8c0736056574ac35db4383a46f53e8c37a1abb45f161014e25e` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x0` / `919069313478669187b811ac32c1e72f87254865617ac1aef54c18445264792d` | EFFECT_EPL /`2E0` | `0xF60A8` | 47648 | `d5308d5dea5ae026515e34c020f742a2f51efae735a773c43c54a385adb3269a` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x0` / `919069313478669187b811ac32c1e72f87254865617ac1aef54c18445264792d` | EFFECT_EPL /`2E0` | `0x101AE0` | 15424 | `d058639977fe59c1871f39b766daf3df434f5007fda3c4313630172b18746346` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x0` / `919069313478669187b811ac32c1e72f87254865617ac1aef54c18445264792d` | EFFECT_EPL /`2E0` | `0x105738` | 19488 | `b08694c8c755fd56a97d0ad07b249e732405be4d8f62f8a190bc8970d428818b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x0` / `919069313478669187b811ac32c1e72f87254865617ac1aef54c18445264792d` | EFFECT_EPL /`2E0` | `0x10A370` | 47648 | `170431deb3b3d8ee6f7003650416b4a8d8e1ee89c541d6c61e5b49f9289b1c28` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x0` / `919069313478669187b811ac32c1e72f87254865617ac1aef54c18445264792d` | EFFECT_EPL /`2E0` | `0x115DA8` | 52640 | `9b6ca8d4de9628bf4903b1ff6bfaa859a4a90685ca6ec2ef3d4eb86535dbc5fd` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x0` / `919069313478669187b811ac32c1e72f87254865617ac1aef54c18445264792d` | EFFECT_EPL /`2E2` | `0xE33D8` | 29312 | `981e176b682c9e3a30b54fbb5252f9e007c02f9439aaa9884566d4d14a73399c` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB2798` | 4928 | `563284fee1b74b1e69effbbd82da4a16ff773b347b316a97b7a1d3450cc645d3` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB3AF0` | 4928 | `36984906e5d3d0335928ac1befcf9599aeacd06e83e2f2dbe89fb4522c14a3d1` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB4E48` | 4256 | `120c456ed39aa670686c0618bba11d8715df5838205a3112597c2367212cd5d7` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB5F00` | 4928 | `4845faa04e35a44baeab275bba0b14a79424b29a869f713f9b689792fa836b7e` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB7258` | 4928 | `da1d8752dc6108f893c82147886b6f528bf90fbae63ddf4b27b0ad9a98dea423` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0x0` / `c8f2f454094c29e81128529de3b26bb7bca87226626049b3942ab4e6536a38d4` | EFFECT_EPL /`2E0` | `0xB85B0` | 4256 | `4bf80c41ad86c101cd155907a8c2df36915ba7a1416f4f868d43d3185785fa9b` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x0` / `15a4c3e2e26b7038eb514b303d729a51a46b8cf4d9706640ee81b77a38722c3e` | EFFECT_EPL /`2E0` | `0x33E18` | 3520 | `9e020583165cd927d831f12222947efa418ae21d304b59b23566dfbbb91ac3c1` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x0` / `15a4c3e2e26b7038eb514b303d729a51a46b8cf4d9706640ee81b77a38722c3e` | EFFECT_EPL /`2E0` | `0x34BF0` | 3520 | `b5e5ee9164c8b899660d28270bdb75756566fc93802966a34ee74f63349ed91a` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x0` / `15a4c3e2e26b7038eb514b303d729a51a46b8cf4d9706640ee81b77a38722c3e` | EFFECT_EPL /`2E0` | `0x359C8` | 3520 | `f2ee675ee47e1b502682a44c6cf54ccbb410a1e575944834e8e4f3e3d7b21c88` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x0` / `dcad940b4fdeafea9e8b9a93e43910fd0bbd23dc4df1232316cc2e8ba9af78ef` | EFFECT_EPL /`2E0` | `0x33398` | 2688 | `589848ccfacf62107a00a5ba0084b1c1037f673a9a20e5c1a1055b1ee419e363` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x0` / `dcad940b4fdeafea9e8b9a93e43910fd0bbd23dc4df1232316cc2e8ba9af78ef` | EFFECT_EPL /`2E0` | `0x33E30` | 2688 | `e1f7addd525682c5de6961d4f5eb9994d214e4cd6fc2e772795286efec246fd2` |
| standalone-AMD | `data.cpk::model/pack/em15A.pac::em15A.AMD` | `0x0` / `ef5c8e9c2fbaf23aae685226b16d208cfda6e6c3037a94fd8c99c0fc8fcdd661` | EFFECT_EPL /`2E2` | `0x4DD98` | 1536 | `37b751b165f26de4073aaeb5ddc0daa195c4dffa1a30edbd5ed63c30ce7445e3` |
| standalone-AMD | `data.cpk::model/persona/ps001.AMD` | `0x0` / `014c3a57380840a7e71de0621ac883c0771afb77a36516f90bfca39ee9525b97` | EFFECT_TRACK /`2E3` | `0x4AC98` | 128 | `326abc08e0bedb2e17b2cd63adbfdf6d451fcf869d58ae47d288507bee44fb74` |
| standalone-AMD | `data.cpk::model/persona/ps001.AMD` | `0x0` / `014c3a57380840a7e71de0621ac883c0771afb77a36516f90bfca39ee9525b97` | EFFECT_TRACK /`2E3` | `0x4AD30` | 128 | `96314f7900b15294e8f531ff4248b2786b269253bf1e822be27880b75df798b8` |
| standalone-AMD | `data.cpk::model/persona/ps003.AMD` | `0x0` / `b2aa58f0d4dbfa71d86e02baea7104d37ce1c130daa8ee09c13eb9c8ea0d7075` | EFFECT_TRACK /`2E3` | `0x3A2B8` | 256 | `abb22168cd7b1fd8b81e3fdee6aed2014531ca195760620586eb450d7c159d9b` |
| standalone-AMD | `data.cpk::model/persona/ps003.AMD` | `0x0` / `b2aa58f0d4dbfa71d86e02baea7104d37ce1c130daa8ee09c13eb9c8ea0d7075` | EFFECT_TRACK /`2E3` | `0x3A3D0` | 256 | `193718252ab82a99fb38b95342f2a9fdfa48ab64918744b38b78dd634bee9012` |
| standalone-AMD | `data.cpk::model/persona/ps004.AMD` | `0x0` / `f34a6f75b51fc76a2036c1da20d845e39aa36398005f1e7683590b134f326b9a` | EFFECT_EPL /`2E0` | `0x3BCB8` | 1632 | `a5597f6ef25c1e01763a725778171e7ed750e60cc46ed942b10b37d1f9fdc3f8` |
| standalone-AMD | `data.cpk::model/persona/ps004.AMD` | `0x0` / `f34a6f75b51fc76a2036c1da20d845e39aa36398005f1e7683590b134f326b9a` | EFFECT_EPL /`2E0` | `0x3C330` | 1632 | `d3b7773ebc4e3acc52dca2ae2c5397ab2078e517df48b0d57b91f7e8fa6d2f33` |
| standalone-AMD | `data.cpk::model/persona/ps006.AMD` | `0x0` / `23f1d40f190d910f799f81e41f8fa39f4fdd18f9deead7c441b3a9471561d6a0` | EFFECT_EPL /`2E2` | `0x2B918` | 1536 | `f57de3bdcab92259acaf115268583ca29e7bd9eac77ee0ca243692ed5ba285ea` |
| standalone-AMD | `data.cpk::model/persona/ps00A.AMD` | `0x0` / `8f9b342b45fba93cf34faa40c7fdf4cf79b061e15eeac19a24fad6e2aff2424e` | EFFECT_EPL /`2E2` | `0x25618` | 1152 | `d24e4b1400027ef491e793d784425785ffc04eaa410d2ee06882d3dae07e9694` |
| standalone-AMD | `data.cpk::model/persona/ps00A.AMD` | `0x0` / `8f9b342b45fba93cf34faa40c7fdf4cf79b061e15eeac19a24fad6e2aff2424e` | EFFECT_EPL /`2E2` | `0x25AB0` | 928 | `59554afaa3df5384c64b02b665ecf6b0dad3858e0f506087a88c1ba2dfa05015` |
| standalone-AMD | `data.cpk::model/persona/ps00C.AMD` | `0x0` / `71c03e470d54e14a023dc817aa90f99e1385099d506efd8f864c7fd8298f31ab` | EFFECT_TRACK /`2E3` | `0x36D78` | 192 | `e1deecf2351acf9da815dee1e3311ed3e1950b13077bde35899b6c684095e5f5` |
| standalone-AMD | `data.cpk::model/persona/ps00C.AMD` | `0x0` / `71c03e470d54e14a023dc817aa90f99e1385099d506efd8f864c7fd8298f31ab` | EFFECT_TRACK /`2E3` | `0x36E50` | 192 | `48ec60d76c51ce8d9b88fb3c947e54affc89b5889391859f47c871fb999bac23` |
| standalone-AMD | `data.cpk::model/persona/ps015.AMD` | `0x0` / `1f09b68c96a853cda2dbe8c83a5d366cf4a3b7d2a4fd23f59117b6e9bcf9eb86` | EFFECT_TRACK /`2E3` | `0x394F8` | 192 | `82f26c1293a8d6ccfeb2a11ae731370fd59b91ac99ba7840f05507726ea6937b` |
| standalone-AMD | `data.cpk::model/persona/ps015.AMD` | `0x0` / `1f09b68c96a853cda2dbe8c83a5d366cf4a3b7d2a4fd23f59117b6e9bcf9eb86` | EFFECT_TRACK /`2E3` | `0x395D0` | 192 | `778e5d357cf5b12aef104e2efabf70dea9ad368f4ef05996193024b46c6cff84` |
| standalone-AMD | `data.cpk::model/persona/ps01A.AMD` | `0x0` / `e3e39bbfc5e841e3b9cd5bbb7b362a4dd4a0381e6a713b9aedba3ce58428c106` | EFFECT_EPL /`2E2` | `0x363D8` | 34848 | `14854b7af1c5cd0d047d3a0c0f54c4ab7a5cf870da7508a58e524e3533f6baf9` |
| standalone-AMD | `data.cpk::model/persona/ps01E.AMD` | `0x0` / `23d12e692de287bd5fe6353266afa46b2efccf65ef5b1ecee93131145bc316e7` | EFFECT_TRACK /`2E3` | `0x393D8` | 128 | `46472effb50ba7a1f6bdbf3d769cafc7e502f79a88d837fd42423558806341e4` |
| standalone-AMD | `data.cpk::model/persona/ps01E.AMD` | `0x0` / `23d12e692de287bd5fe6353266afa46b2efccf65ef5b1ecee93131145bc316e7` | EFFECT_TRACK /`2E3` | `0x39470` | 128 | `025539dfe3bee63ab11ec38ab47f76b4fe10870a2268ad0afb12ac1658fab2ef` |
| standalone-AMD | `data.cpk::model/persona/ps023.AMD` | `0x0` / `b65bcdcbb3ad325a3b82522a6520989593ee6467fa50d726ef2df05aa1801a40` | EFFECT_TRACK /`2E3` | `0x34098` | 192 | `8d21de8b0776d3a2f554089e53d0f9ea5dda894c29ba7e756f5934afd0e536d0` |
| standalone-AMD | `data.cpk::model/persona/ps023.AMD` | `0x0` / `b65bcdcbb3ad325a3b82522a6520989593ee6467fa50d726ef2df05aa1801a40` | EFFECT_TRACK /`2E3` | `0x34170` | 192 | `13a791faee70f91b4acd142e049793f04aeb12399a1471eef4d74535095e49f1` |
| standalone-AMD | `data.cpk::model/persona/ps030.AMD` | `0x0` / `eb2da5717c4be137a7478c1f5a6cc4ea5c8718c9deff3db2fe3cf9f5b7c26b36` | EFFECT_EPL /`2E2` | `0x30D58` | 1184 | `997a67853e3a30925bded4c7cd3d92645cc9bd92d4675a2777a907cb21016e1d` |
| standalone-AMD | `data.cpk::model/persona/ps031.AMD` | `0x0` / `e4425439bd001bca4294f0b0a421e0f8efecffb1d5eb064d93eb7c3e3fa64c3b` | EFFECT_EPL /`2E2` | `0x34FB8` | 672 | `ab89b3cfedb0663d99a022abf13f66f6a81e57d78167a74bc715ad39356349d6` |
| standalone-AMD | `data.cpk::model/persona/ps032.AMD` | `0x0` / `7bf3cdb3aad5150ca90ed39287cf48638a1d30010fa3938ba55db30754c7619c` | EFFECT_TRACK /`2E3` | `0x46218` | 128 | `71dae33672df977569321e4cd9c892c2db49b2d9464cf023b9820407a65fd298` |
| standalone-AMD | `data.cpk::model/persona/ps032.AMD` | `0x0` / `7bf3cdb3aad5150ca90ed39287cf48638a1d30010fa3938ba55db30754c7619c` | EFFECT_TRACK /`2E3` | `0x462B0` | 128 | `c008083bad50abacb68a726f0375ce4874413f61539dc9ffa14003a98f948345` |
| standalone-AMD | `data.cpk::model/persona/ps033.AMD` | `0x0` / `284bb4948a98d722adaa0122f1d0c5ef6d8af1d5893acef666369620531b26db` | EFFECT_TRACK /`2E3` | `0x33678` | 128 | `159b646be29bd53e9c428b1ecf05c6b9723b83e4ab7b095c5773116ebaca1062` |
| standalone-AMD | `data.cpk::model/persona/ps033.AMD` | `0x0` / `284bb4948a98d722adaa0122f1d0c5ef6d8af1d5893acef666369620531b26db` | EFFECT_TRACK /`2E3` | `0x33710` | 128 | `d7c1cc87c7c8953671fc5a2a1548bbd6705052605e774cbeee800d06b7a3e327` |
| standalone-AMD | `data.cpk::model/persona/ps036.AMD` | `0x0` / `1569d41b240f7c4f8075dd1edec046eb07abf7df68fa2fe16256f6b030fa327d` | EFFECT_TRACK /`2E3` | `0x48778` | 192 | `64ed4b3cb0daaf55cf7dbdbfc8d593646d57ab6eb8b9e9068dbe062efcb77b4c` |
| standalone-AMD | `data.cpk::model/persona/ps036.AMD` | `0x0` / `1569d41b240f7c4f8075dd1edec046eb07abf7df68fa2fe16256f6b030fa327d` | EFFECT_TRACK /`2E3` | `0x48850` | 192 | `ec4a52488a015ff8d6eff2b659534c19d17d22952dd24c5703fc94a8ed508ff5` |
| standalone-AMD | `data.cpk::model/persona/ps039.AMD` | `0x0` / `854fb4fa078d9107433c635ad67679799ebc0f05d775f41d8b862e4f28e4fc40` | EFFECT_TRACK /`2E3` | `0x36FB8` | 128 | `2cb461c600ae59a83c76627eb87883403b41612b1f7cdbd3177ff3d011e70a7a` |
| standalone-AMD | `data.cpk::model/persona/ps039.AMD` | `0x0` / `854fb4fa078d9107433c635ad67679799ebc0f05d775f41d8b862e4f28e4fc40` | EFFECT_TRACK /`2E3` | `0x37050` | 128 | `fc79f1f4dd86492e4efe603be8916579a3f17eac1fa59de9f9c985c537dd01d3` |
| standalone-AMD | `data.cpk::model/persona/ps03C.AMD` | `0x0` / `df9ea80b06685b84fca82fce3480068adae70a44a0245f8e586c74e386813998` | EFFECT_TRACK /`2E3` | `0x383D8` | 128 | `189696e813845ab8248a867c231dd873820547d4ab0b578c9cbefc4ef76dc1c7` |
| standalone-AMD | `data.cpk::model/persona/ps03C.AMD` | `0x0` / `df9ea80b06685b84fca82fce3480068adae70a44a0245f8e586c74e386813998` | EFFECT_TRACK /`2E3` | `0x38470` | 128 | `ddbda8afce3bfcf1d10179474094c0694ebbbdfcdbb2bb3e6308073e91b94c3a` |
| standalone-AMD | `data.cpk::model/persona/ps03E.AMD` | `0x0` / `8b0ac484d8aa303e65a80958d95439be7c374eb99e5e2cd675c0a79c6e64b55a` | EFFECT_EPL /`2E2` | `0x29B58` | 3200 | `304c1bb0b722c2eb213e6ea47cccbdbea6f3c0aef201cd552c833ebcf95d2a39` |
| standalone-AMD | `data.cpk::model/persona/ps045.AMD` | `0x0` / `6e3cf2d127fa47292869b77636ed97eb344d1ba4eff21cf0b2dbfb9b3ae1a5e6` | EFFECT_TRACK /`2E3` | `0x2E598` | 320 | `8e447fbfdcf9a897949c53a8d39fe8f706ad154c2c00d6f7e4c3547c7d9485b3` |
| standalone-AMD | `data.cpk::model/persona/ps045.AMD` | `0x0` / `6e3cf2d127fa47292869b77636ed97eb344d1ba4eff21cf0b2dbfb9b3ae1a5e6` | EFFECT_TRACK /`2E3` | `0x2E6F0` | 320 | `436661a957bbc8b766499091c2a8dc13d8f845fceca80805d84d8cd31079dbfc` |
| standalone-AMD | `data.cpk::model/persona/ps04C.AMD` | `0x0` / `9d98eab503ea6bd7dab246dc3f1026aba5cabe838cd29b4f83be50420d27bb09` | EFFECT_EPL /`2E0` | `0x3A818` | 1152 | `491715365bda04604d3fb1bc29e6f33f448752ffa0f392e64401d8f53a9710a6` |
| standalone-AMD | `data.cpk::model/persona/ps04C.AMD` | `0x0` / `9d98eab503ea6bd7dab246dc3f1026aba5cabe838cd29b4f83be50420d27bb09` | EFFECT_EPL /`2E0` | `0x3ACB0` | 1152 | `48bcde029679ebbe175d7813d386db9e7d2be09cdfe75017ae4b653ad87a5f38` |
| standalone-AMD | `data.cpk::model/persona/ps051.AMD` | `0x0` / `c60876c6fb2ac77e5fa3cda43a5e3696a29ac8d9dc4e4bdc8d3e2c05f272330c` | EFFECT_TRACK /`2E3` | `0x3ED18` | 128 | `8ce368be6f68210f51f255512800e6c1a73ee15523af998c4712558029952174` |
| standalone-AMD | `data.cpk::model/persona/ps051.AMD` | `0x0` / `c60876c6fb2ac77e5fa3cda43a5e3696a29ac8d9dc4e4bdc8d3e2c05f272330c` | EFFECT_TRACK /`2E3` | `0x3EDB0` | 128 | `265353b413a91eb77eaa731311e39dbef2fd0093288ee950e5a7aaf48588189d` |
| standalone-AMD | `data.cpk::model/persona/ps054.AMD` | `0x0` / `b8dfef9b524d4dcd66610c38be72033ffca4e2d965c67fa15140097a1912732a` | EFFECT_TRACK /`2E3` | `0x3F498` | 128 | `d83901085e503d807e03694fc43548992d32354902d2168747ec19daedbf763e` |
| standalone-AMD | `data.cpk::model/persona/ps054.AMD` | `0x0` / `b8dfef9b524d4dcd66610c38be72033ffca4e2d965c67fa15140097a1912732a` | EFFECT_TRACK /`2E3` | `0x3F530` | 128 | `40e2f6bb14c2f6d61c45d604bf71c5753072e129be86289e99aad4f53e59d950` |
| standalone-AMD | `data.cpk::model/persona/ps058.AMD` | `0x0` / `fc2aa887d2d19b24076920567f908fc2f2c8176c52b8936d9b83842ddd032a55` | EFFECT_EPL /`2E2` | `0x35138` | 672 | `cfe6d20206e90e4c78cd452c07b8e05e6b1c0065a63072aa7a79fc4cf7513258` |
| standalone-AMD | `data.cpk::model/persona/ps058.AMD` | `0x0` / `fc2aa887d2d19b24076920567f908fc2f2c8176c52b8936d9b83842ddd032a55` | EFFECT_EPL /`2E2` | `0x353F0` | 672 | `5746ba1f06b22ae9bf2302460776a1a41e2f65769bce765ad4feef07873a28b7` |
| standalone-AMD | `data.cpk::model/persona/ps059.AMD` | `0x0` / `68f6b5368a38f026680a80f040d6f68309acaedf0e600bd3a3e960a8c62818d7` | EFFECT_EPL /`2E2` | `0x3A738` | 1184 | `fcafabaeeae7809adefbe49ca99e5ab6488f0f4e04f346c2d5e3a0ab5efa3f95` |
| standalone-AMD | `data.cpk::model/persona/ps059.AMD` | `0x0` / `68f6b5368a38f026680a80f040d6f68309acaedf0e600bd3a3e960a8c62818d7` | EFFECT_EPL /`2E2` | `0x3ABF0` | 1152 | `135836be18b0f46cff985a84f7d2732e9bd1999fb8ae8ef9dbd86b045f45d054` |
| standalone-AMD | `data.cpk::model/persona/ps05F.AMD` | `0x0` / `428713f52c222ae68989cdd887d115e83c1689203628b50f5c9cc8b68ece8797` | EFFECT_EPL /`2E2` | `0x32C58` | 672 | `037319226d5ebd3916ac5db1ba6191b8dc793cb30a54c047f3b50260e315e30a` |
| standalone-AMD | `data.cpk::model/persona/ps064.AMD` | `0x0` / `8e8f58639f42df31f5ca108b141a3d3fde25802bd699277121c83e63a74fb093` | EFFECT_EPL /`2E2` | `0x3E578` | 672 | `aca8c3a28ff2c23b760002932d4a7098da725f888433380ed29aa7e1e9bb8370` |
| standalone-AMD | `data.cpk::model/persona/ps069.AMD` | `0x0` / `c0cfcade874a8853e2bd325c22677333121940012df13c4f5c3d6c2099452de0` | EFFECT_EPL /`2E2` | `0x37638` | 672 | `3ea4c7e4dfdfbe3924f6f9e5f203399edf3d053a4a2ad9acfe490f3d5bc68abf` |
| standalone-AMD | `data.cpk::model/persona/ps070.AMD` | `0x0` / `5da49210aa0557ec31f6ee51ef051b03256d05547001f3c385ae4b66b548604c` | EFFECT_TRACK /`2E3` | `0x52E78` | 128 | `6cf7114cc45edd3b074040b61eaa2daec942a22519c8479f627a19dd97eda0aa` |
| standalone-AMD | `data.cpk::model/persona/ps070.AMD` | `0x0` / `5da49210aa0557ec31f6ee51ef051b03256d05547001f3c385ae4b66b548604c` | EFFECT_TRACK /`2E3` | `0x52F10` | 128 | `9dc79d008c698e765a971b31ad098547b5d79215479f136cfabec7fe2db88e96` |
| standalone-AMD | `data.cpk::model/persona/ps071.AMD` | `0x0` / `991df6a7f4ef35eb51e376793191cc6e176e28c10edf09867d27392ec74dd9dd` | EFFECT_EPL /`2E0` | `0x488D8` | 18624 | `8088bd99bfcc4dcc1941c43461b007ee409309b7bf56cbc52213a714bf1ddba9` |
| standalone-AMD | `data.cpk::model/persona/ps071.AMD` | `0x0` / `991df6a7f4ef35eb51e376793191cc6e176e28c10edf09867d27392ec74dd9dd` | EFFECT_EPL /`2E0` | `0x4D1B0` | 18624 | `b4a2ad781e2d91320ddc78c57bd5c98292c174256449fa26450d99264f78b7b7` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x0` / `96a0debeb7a0d2cb5dcbbb1968c05f04a7c7770128427956b988b28272ecab88` | EFFECT_EPL /`2E2` | `0x150F8` | 1664 | `984cc7c0344575ff9fe1e11ef6dfd4aabba5cd51a5d98e99a919ef9add56765b` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x0` / `96a0debeb7a0d2cb5dcbbb1968c05f04a7c7770128427956b988b28272ecab88` | EFFECT_EPL /`2E2` | `0x15790` | 1184 | `5deaf8dd9a0c559e11782269de95a9039e6f44c9e21769ba4545acd6c9f829e6` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x0` / `96a0debeb7a0d2cb5dcbbb1968c05f04a7c7770128427956b988b28272ecab88` | EFFECT_EPL /`2E2` | `0x15C48` | 1184 | `2556089172b1295bba26d86c02a394369bbf932afe52496d988279cdfcce5e58` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x0` / `96a0debeb7a0d2cb5dcbbb1968c05f04a7c7770128427956b988b28272ecab88` | EFFECT_EPL /`2E2` | `0x16100` | 1184 | `4730b2c923079635fb28d25e1f28ddcc58f44a4566e175ffc0ec2a2fa48896a7` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x0` / `96a0debeb7a0d2cb5dcbbb1968c05f04a7c7770128427956b988b28272ecab88` | EFFECT_EPL /`2E2` | `0x165B8` | 1184 | `928edab1557cefd85305a265ffed19101d7bc8e2bf2153d4dfa9c57299f0221c` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x0` / `96a0debeb7a0d2cb5dcbbb1968c05f04a7c7770128427956b988b28272ecab88` | EFFECT_EPL /`2E2` | `0x16A70` | 1184 | `2e42702f12ce029cca2a6e8c1bd2a10e9b4a235d2c22448c5e3b05b4593ee371` |
| standalone-AMD | `data.cpk::model/persona/ps087.AMD` | `0x0` / `f990e60abac4de1288b6a01de262f3ddb36839e44921282e39cb929691db8bc2` | EFFECT_EPL /`2E2` | `0x2BED8` | 928 | `f9fbd87ce3f5919a0d16aa7f154caeb4576cc770acd870a46885f72226c20a1e` |
| standalone-AMD | `data.cpk::model/persona/ps088.AMD` | `0x0` / `d70fac74eef86ccbdeff72bf2f31d7823b18cb75aa9d623fbc4e0eca2f7ae0d3` | EFFECT_TRACK /`2E3` | `0x41218` | 128 | `efd07156b2e92e0e24ae0f3dc64005347b664efa0980b6f9dcf9a8fbf90b57b9` |
| standalone-AMD | `data.cpk::model/persona/ps088.AMD` | `0x0` / `d70fac74eef86ccbdeff72bf2f31d7823b18cb75aa9d623fbc4e0eca2f7ae0d3` | EFFECT_TRACK /`2E3` | `0x412B0` | 256 | `08ff2e81684c020567d27bb9ed1c71341f24afb7faa9885db7f1394f6410bbd8` |
| standalone-AMD | `data.cpk::model/persona/ps08F.AMD` | `0x0` / `02bb524d099a6e2c4de9d814ba47f49959867bb4aa9450271c7d44279a9d6052` | EFFECT_TRACK /`2E3` | `0x2F7F8` | 128 | `afd01e182259de2ee401bf1584a7ba1d038f32e3c91695cf5e4f18a76a87cd84` |
| standalone-AMD | `data.cpk::model/persona/ps08F.AMD` | `0x0` / `02bb524d099a6e2c4de9d814ba47f49959867bb4aa9450271c7d44279a9d6052` | EFFECT_TRACK /`2E3` | `0x2F890` | 128 | `7c3eb1aca5be36256014709654598bd6ef88b24d6a0679a47b1e5fd0f188cb17` |
| standalone-AMD | `data.cpk::model/persona/ps092.AMD` | `0x0` / `8525db7e296d3e389ac19483d2856fbf3c5659d7a8853047f011cc006f9edef5` | EFFECT_EPL /`2E2` | `0x397B8` | 1696 | `49a2af5d86fdabc379306bcbb6f43760d99ba2009994ce95b6ace10b50d1f7cf` |
| standalone-AMD | `data.cpk::model/persona/ps092.AMD` | `0x0` / `8525db7e296d3e389ac19483d2856fbf3c5659d7a8853047f011cc006f9edef5` | EFFECT_EPL /`2E2` | `0x39E70` | 1696 | `99c07df45ee582cfaefb544b2a20407394d8ac7207f92f98a556057f111eab22` |
| standalone-AMD | `data.cpk::model/persona/ps09E.AMD` | `0x0` / `fc4be5a145455723145ed3956193ca007ffcc678e46b6984c639fb32f76132b5` | EFFECT_EPL /`2E2` | `0x34B18` | 672 | `53eb629d038e63a48e15bb2783aeda4eab9fac63ef59743b0cff0eb16804cfaa` |
| standalone-AMD | `data.cpk::model/persona/ps0B8.AMD` | `0x0` / `c686a22cfe27bf80f9851769e2e2fbbe317cc2a4681745e8f7acf89f00451ea1` | EFFECT_TRACK /`2E3` | `0x10738` | 192 | `8aa73b950b900ec335c1966994b57f841ab5b46305476b56ba8a2ed29b84b056` |
| standalone-AMD | `data.cpk::model/persona/ps0B9.AMD` | `0x0` / `53db0b71061b7bd3d60c0b7709fbd8871d5c6bbf92dca66fedf68a5ba82d5da7` | EFFECT_EPL /`2E2` | `0x40D58` | 672 | `d7faead7196843b11c23a4d1659e5fea16e37ae8d44b8398730c85737f00de64` |
| standalone-AMD | `data.cpk::model/persona/ps0B9.AMD` | `0x0` / `53db0b71061b7bd3d60c0b7709fbd8871d5c6bbf92dca66fedf68a5ba82d5da7` | EFFECT_EPL /`2E2` | `0x41010` | 672 | `2771d318954051486261f2b534b60b705a047ad20f04337a3079a895b3affcd4` |
| standalone-AMD | `data.cpk::model/persona/ps0BD.AMD` | `0x0` / `703d2726b6c45897f5fc95663af76cbc2c4a8e6c266789057545eebaf1412294` | EFFECT_TRACK /`2E3` | `0x46B78` | 192 | `c63960524ca065db2d591dbec0e285605e6cfc9a939735c5411ae750c5a5276c` |
| standalone-AMD | `data.cpk::model/persona/ps0BD.AMD` | `0x0` / `703d2726b6c45897f5fc95663af76cbc2c4a8e6c266789057545eebaf1412294` | EFFECT_TRACK /`2E3` | `0x46C50` | 128 | `89f62c9c8c547c31bd62a1215995d9764003b817bc375bdc1b114b42969d8930` |
| standalone-AMD | `data.cpk::model/persona/ps0BD.AMD` | `0x0` / `703d2726b6c45897f5fc95663af76cbc2c4a8e6c266789057545eebaf1412294` | EFFECT_TRACK /`2E3` | `0x46CE8` | 192 | `768d88cba135f29193fbfb405f88b2cf4dcf9da8e44441db0155f8c6948e07d5` |
| standalone-AMD | `data.cpk::model/persona/ps0BD.AMD` | `0x0` / `703d2726b6c45897f5fc95663af76cbc2c4a8e6c266789057545eebaf1412294` | EFFECT_TRACK /`2E3` | `0x46DC0` | 128 | `79eacfd7d975c69591d84daa4a11390689440a682ca3439801c79cd4944cb3f0` |
| standalone-AMD | `data.cpk::model/persona/ps0C0.AMD` | `0x0` / `18d2a551db2d95d1d6f492e3cf22199dd19f3621e2ea3c99c0856ae07ec0546a` | EFFECT_EPL /`2E0` | `0x43648` | 672 | `873ab46589602dc00a79eab998d0a0a719f844b4c06cd74cb3d64743df04f110` |
| standalone-AMD | `data.cpk::model/persona/ps0C0.AMD` | `0x0` / `18d2a551db2d95d1d6f492e3cf22199dd19f3621e2ea3c99c0856ae07ec0546a` | EFFECT_TRACK /`2E3` | `0x43498` | 192 | `479499f49bf7c571e04e6cbd89399e5e99876378ec44e2a4c9d4bfa86639a010` |
| standalone-AMD | `data.cpk::model/persona/ps0C0.AMD` | `0x0` / `18d2a551db2d95d1d6f492e3cf22199dd19f3621e2ea3c99c0856ae07ec0546a` | EFFECT_TRACK /`2E3` | `0x43570` | 192 | `60d44e4d6b036f4cc0a4989e3ea30343ddebb0b5470b70ff2d53000312cf8bb5` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x0` / `3f7f10665d246414f744fb433a376b5b4018b6e276205126fcd29d9e31b6bd84` | EFFECT_EPL /`2E0` | `0x46DD8` | 544 | `eab8aabdffae847c096617d81042102dc13e6303f4527f2e710d96984cafb539` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x0` / `3f7f10665d246414f744fb433a376b5b4018b6e276205126fcd29d9e31b6bd84` | EFFECT_EPL /`2E0` | `0x471C0` | 544 | `cf6998d8e4f55fcea67520df27b12bc90856c70293fd652e195148dd06f30670` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x0` / `3f7f10665d246414f744fb433a376b5b4018b6e276205126fcd29d9e31b6bd84` | EFFECT_EPL /`2E0` | `0x475A8` | 672 | `873ab46589602dc00a79eab998d0a0a719f844b4c06cd74cb3d64743df04f110` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x0` / `3f7f10665d246414f744fb433a376b5b4018b6e276205126fcd29d9e31b6bd84` | EFFECT_TRACK /`2E3` | `0x47010` | 192 | `8cecd667f95330b6001e605a18b0f51ae3738c5806ead0106b4a2bab898ff5ad` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x0` / `3f7f10665d246414f744fb433a376b5b4018b6e276205126fcd29d9e31b6bd84` | EFFECT_TRACK /`2E3` | `0x470E8` | 192 | `272280227e8afd63fba7da5ed8e60ff7d135bb051e6dd796c83767ed1e8d51a5` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x0` / `3f7f10665d246414f744fb433a376b5b4018b6e276205126fcd29d9e31b6bd84` | EFFECT_TRACK /`2E3` | `0x473F8` | 192 | `6cacfef66e2238396c43df97769c83a7757359dffc827053785dbcbc3ab10f46` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x0` / `3f7f10665d246414f744fb433a376b5b4018b6e276205126fcd29d9e31b6bd84` | EFFECT_TRACK /`2E3` | `0x474D0` | 192 | `4c1ee585ac2a1812a276d603629b9290ce88aaf30fadef9b0a182e2323a89007` |
| standalone-AMD | `data.cpk::model/persona/ps0C2.AMD` | `0x0` / `363ae013bd81627141b7612ddf1fc486fdaa28358988ba8bff621ad38dcba751` | EFFECT_EPL /`2E0` | `0x4CAD8` | 672 | `873ab46589602dc00a79eab998d0a0a719f844b4c06cd74cb3d64743df04f110` |
| standalone-AMD | `data.cpk::model/persona/ps0C2.AMD` | `0x0` / `363ae013bd81627141b7612ddf1fc486fdaa28358988ba8bff621ad38dcba751` | EFFECT_TRACK /`2E3` | `0x4C0F8` | 192 | `7ae1c593923ea243977fecec695790f749c684a91dabb70b7d96fc8aafbe40eb` |
| standalone-AMD | `data.cpk::model/persona/ps0C2.AMD` | `0x0` / `363ae013bd81627141b7612ddf1fc486fdaa28358988ba8bff621ad38dcba751` | EFFECT_TRACK /`2E3` | `0x4C1D0` | 1024 | `a6c0b2139ff418889f390d334eff56dc66a81f2c647c77178410dc05b9ba9061` |
| standalone-AMD | `data.cpk::model/persona/ps0C2.AMD` | `0x0` / `363ae013bd81627141b7612ddf1fc486fdaa28358988ba8bff621ad38dcba751` | EFFECT_TRACK /`2E3` | `0x4C5E8` | 192 | `5bf89e117aacc4a102b8df48e2efa4da10fe267eb419817a30b142a269ad1d61` |
| standalone-AMD | `data.cpk::model/persona/ps0C2.AMD` | `0x0` / `363ae013bd81627141b7612ddf1fc486fdaa28358988ba8bff621ad38dcba751` | EFFECT_TRACK /`2E3` | `0x4C6C0` | 1024 | `42547a6c315122058958707baacb4a1a0015cd580d96f88692917b1afbdfbbcc` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_EPL /`2E0` | `0x4F798` | 18048 | `00ef2f47924c30d240cf6bd02c9101a881a21adcb290add50843c3a2d43381e4` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_EPL /`2E0` | `0x542C8` | 18048 | `4c2c732890301098647aece24d070ffacd68dc081511fa43e09b9722aafee583` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_EPL /`2E0` | `0x58DF8` | 18048 | `2139513712eb06d34429415cd1eeb0df550cc0331e0655ea6a78c53851d7395c` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_EPL /`2E0` | `0x5D928` | 18048 | `1f494b4ceaa207d76dcfe7e78421497cbecc294b58343f8c0d44ab53c1ed533d` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_EPL /`2E0` | `0x62458` | 18048 | `53c7b7a3e57e9b07c34671c9b989e0575d7ac01cdad1487c16be86ad0cee684c` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_EPL /`2E0` | `0x66AF0` | 672 | `bb33f3f29210322a6d150a1f41fb1a3aabc32ee7497579d9e68634471ac28c72` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_EPL /`2E0` | `0x66DA8` | 18048 | `91d3bf101e754db5f53bbb9e0639bb7bc6de556f3706ee6502a07c5829d8ae9f` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_TRACK /`2E3` | `0x53E30` | 1152 | `046721be22ca8fb404d2af6c49d09f8957909bc1acace04be44dbf70f290c380` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_TRACK /`2E3` | `0x58960` | 1152 | `68c9f6388e027542e017caa85da9c2ed04bbce8c4677858f1f27e5ca67ba1677` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_TRACK /`2E3` | `0x5D490` | 1152 | `998c90d543c537a36b3a10877b21c6682944b882534afe02c24e049dc8b2bf6b` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x0` / `4e1606944f9e754c074f21458ac7b4f4b991dfba1be1bfb879cfd82b62f98c18` | EFFECT_TRACK /`2E3` | `0x61FC0` | 1152 | `04b1357faae10c513e3c51613c1f8d4f02b95d9064ec19d1010faa390e369e38` |
| standalone-AMD | `data.cpk::model/persona/ps0C4.AMD` | `0x0` / `979bbc98c3f8789ee25380ccaeb2022eef203401d3ed19406aaac49efb27dd4a` | EFFECT_EPL /`2E0` | `0x45268` | 672 | `873ab46589602dc00a79eab998d0a0a719f844b4c06cd74cb3d64743df04f110` |
| standalone-AMD | `data.cpk::model/persona/ps0C4.AMD` | `0x0` / `979bbc98c3f8789ee25380ccaeb2022eef203401d3ed19406aaac49efb27dd4a` | EFFECT_TRACK /`2E3` | `0x45138` | 128 | `48e82fbff47d6412c25f97b33fb8c257b75d21c8bbfddb0bff7e933cd4e4bb86` |
| standalone-AMD | `data.cpk::model/persona/ps0C4.AMD` | `0x0` / `979bbc98c3f8789ee25380ccaeb2022eef203401d3ed19406aaac49efb27dd4a` | EFFECT_TRACK /`2E3` | `0x451D0` | 128 | `5e518d37f39ce8eef8f6302c4fc258ab6a1617d754c9a56689c1cf828d28dc31` |
| standalone-AMD | `data.cpk::model/persona/ps0C5.AMD` | `0x0` / `514ada68bba3885fa496d7c32c9476e39ccd6b6e17cf0bf4e98bcc8f0ad9c3d8` | EFFECT_EPL /`2E0` | `0x46D28` | 672 | `873ab46589602dc00a79eab998d0a0a719f844b4c06cd74cb3d64743df04f110` |
| standalone-AMD | `data.cpk::model/persona/ps0C5.AMD` | `0x0` / `514ada68bba3885fa496d7c32c9476e39ccd6b6e17cf0bf4e98bcc8f0ad9c3d8` | EFFECT_TRACK /`2E3` | `0x46BF8` | 128 | `c720e4fec9194af07cd6c47b70fffede68bf92ace37a5e7df420fb551346d5ce` |
| standalone-AMD | `data.cpk::model/persona/ps0C5.AMD` | `0x0` / `514ada68bba3885fa496d7c32c9476e39ccd6b6e17cf0bf4e98bcc8f0ad9c3d8` | EFFECT_TRACK /`2E3` | `0x46C90` | 128 | `153242b477ecea8dc92b9cb63de0a255a77d0244c62c7bf57fb06530f867ea08` |
| standalone-AMD | `data.cpk::model/persona/ps0C6.AMD` | `0x0` / `60e52bb01e78eaf8329af2bc9fa10d121ffa652a1fc7edf5f598eb30cef687e8` | EFFECT_EPL /`2E0` | `0x46748` | 672 | `7176d5ce3c9ba15116933f4cc46f93028ca6704282ffd150cc516e8ff7c1b277` |
| standalone-AMD | `data.cpk::model/persona/ps0C6.AMD` | `0x0` / `60e52bb01e78eaf8329af2bc9fa10d121ffa652a1fc7edf5f598eb30cef687e8` | EFFECT_TRACK /`2E3` | `0x46618` | 128 | `393e79ce71b38dabfcfd2c2a4e0e7e79af41f2bf0c9972df60eb330ac781b03b` |
| standalone-AMD | `data.cpk::model/persona/ps0C6.AMD` | `0x0` / `60e52bb01e78eaf8329af2bc9fa10d121ffa652a1fc7edf5f598eb30cef687e8` | EFFECT_TRACK /`2E3` | `0x466B0` | 128 | `ae58a728ffb578fdd8561b6e7d5dddcafbe1d2a7ed3f788f03979d0de2c1b898` |
| standalone-AMD | `data.cpk::model/persona/ps0C7.AMD` | `0x0` / `9d1fc65ea00d46317d1335460f8b63c080ec6d4f2f914fe71df8a3c71e31b788` | EFFECT_EPL /`2E0` | `0x3F0A8` | 672 | `a3a82cfd817e2a42b21a35baa57ff031bbc0b8df53f3d4a9a29f9a7a6bba663f` |
| standalone-AMD | `data.cpk::model/persona/ps0C7.AMD` | `0x0` / `9d1fc65ea00d46317d1335460f8b63c080ec6d4f2f914fe71df8a3c71e31b788` | EFFECT_TRACK /`2E3` | `0x3EF78` | 128 | `8d75c5d618d2eacbdd2f3cb514bb4cd0ad9908330c38c0ac2088ea954a17f450` |
| standalone-AMD | `data.cpk::model/persona/ps0C7.AMD` | `0x0` / `9d1fc65ea00d46317d1335460f8b63c080ec6d4f2f914fe71df8a3c71e31b788` | EFFECT_TRACK /`2E3` | `0x3F010` | 128 | `9e4d56013a7bcf6335568541882c7faee4b328f89cde6bcda30be86352a11a87` |
| standalone-AMD | `data.cpk::model/persona/ps0CA.AMD` | `0x0` / `f59cb483dbd1baa30efd367c420c1d1ae52a6b3fde10314d78b9d1d16c930041` | EFFECT_EPL /`2E0` | `0x40CB8` | 1632 | `c6b062151f15be5ff3253734b2a74bcd962b7bd403bee9085624b2bbb02d9698` |
| standalone-AMD | `data.cpk::model/persona/ps0CA.AMD` | `0x0` / `f59cb483dbd1baa30efd367c420c1d1ae52a6b3fde10314d78b9d1d16c930041` | EFFECT_EPL /`2E0` | `0x41330` | 1632 | `8f5f43a3247c428e66f714dae4ef3756df28f81a0e236021ac8a0f8c5acb0ccf` |
| standalone-AMD | `data.cpk::model/persona/ps0CA.AMD` | `0x0` / `f59cb483dbd1baa30efd367c420c1d1ae52a6b3fde10314d78b9d1d16c930041` | EFFECT_EPL /`2E0` | `0x419A8` | 672 | `0bcc9c0a4d2108c20afad026888f33952d7d969ad50afff1b5d3877736606cf1` |
| standalone-AMD | `data.cpk::model/persona/ps0CB.AMD` | `0x0` / `030b81fa511023d68b144f3431427705e2cea6a92e67f78c88b4ef3eea45766c` | EFFECT_EPL /`2E0` | `0x3D3B8` | 672 | `0bcc9c0a4d2108c20afad026888f33952d7d969ad50afff1b5d3877736606cf1` |
| standalone-AMD | `data.cpk::model/persona/ps0CC.AMD` | `0x0` / `bdb6f28872f0f5b7c7637f653d60655144661fb75e74505ce19214c2ae7cb9ac` | EFFECT_EPL /`2E0` | `0x3FD78` | 672 | `5009920a7f39eb0361a4cf51e2e8decd591a9277d28320ccc45bf2e533d237dd` |
| standalone-AMD | `data.cpk::model/persona/ps0CC.AMD` | `0x0` / `bdb6f28872f0f5b7c7637f653d60655144661fb75e74505ce19214c2ae7cb9ac` | EFFECT_TRACK /`2E3` | `0x3F898` | 256 | `6ca52a0df2d116677632b77249c1bfce24920f8b46619ca1f8a6501b1182a485` |
| standalone-AMD | `data.cpk::model/persona/ps0CC.AMD` | `0x0` / `bdb6f28872f0f5b7c7637f653d60655144661fb75e74505ce19214c2ae7cb9ac` | EFFECT_TRACK /`2E3` | `0x3F9B0` | 320 | `41bda57c5efe06601c31e90665cdf64b5a4d78e1122ff36cef95b3446c3d66a2` |
| standalone-AMD | `data.cpk::model/persona/ps0CC.AMD` | `0x0` / `bdb6f28872f0f5b7c7637f653d60655144661fb75e74505ce19214c2ae7cb9ac` | EFFECT_TRACK /`2E3` | `0x3FB08` | 256 | `10453adc1badee065fb3910e3d0e8d00f5172949d133ac88fda7776b86416a8c` |
| standalone-AMD | `data.cpk::model/persona/ps0CC.AMD` | `0x0` / `bdb6f28872f0f5b7c7637f653d60655144661fb75e74505ce19214c2ae7cb9ac` | EFFECT_TRACK /`2E3` | `0x3FC20` | 320 | `234790d8ab6871516a1c0bf8e279ae055dc0f0749ac4394cfcee60d695d49895` |
| standalone-AMD | `data.cpk::model/persona/ps0CD.AMD` | `0x0` / `c3fd2c385b22f35f7546ca2e54754fe97ccfcedd537ecbd4ac64d27f6529c0ce` | EFFECT_EPL /`2E0` | `0x4E7C8` | 672 | `5009920a7f39eb0361a4cf51e2e8decd591a9277d28320ccc45bf2e533d237dd` |
| standalone-AMD | `data.cpk::model/persona/ps0CD.AMD` | `0x0` / `c3fd2c385b22f35f7546ca2e54754fe97ccfcedd537ecbd4ac64d27f6529c0ce` | EFFECT_TRACK /`2E3` | `0x4E698` | 128 | `5ddd2c1438b34fdd21bd24706083b5ebb27e19e98d46ca94c2194744b6b9e3c0` |
| standalone-AMD | `data.cpk::model/persona/ps0CD.AMD` | `0x0` / `c3fd2c385b22f35f7546ca2e54754fe97ccfcedd537ecbd4ac64d27f6529c0ce` | EFFECT_TRACK /`2E3` | `0x4E730` | 128 | `52c56a6b11e23284129bc651e78b140b180fcf72e234a181935a881065bc536f` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x0` / `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | EFFECT_EPL /`2E0` | `0x5ECB0` | 544 | `eab8aabdffae847c096617d81042102dc13e6303f4527f2e710d96984cafb539` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x0` / `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | EFFECT_EPL /`2E0` | `0x5F098` | 544 | `cf6998d8e4f55fcea67520df27b12bc90856c70293fd652e195148dd06f30670` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x0` / `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | EFFECT_EPL /`2E0` | `0x5F480` | 672 | `873ab46589602dc00a79eab998d0a0a719f844b4c06cd74cb3d64743df04f110` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x0` / `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | EFFECT_EPL /`2E2` | `0x5E878` | 1056 | `43cb8b6d9289ca2bca4468d55d40c1fdd789d4b5fba45deee718d67a74586eb3` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x0` / `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | EFFECT_TRACK /`2E3` | `0x5EEE8` | 192 | `8cecd667f95330b6001e605a18b0f51ae3738c5806ead0106b4a2bab898ff5ad` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x0` / `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | EFFECT_TRACK /`2E3` | `0x5EFC0` | 192 | `272280227e8afd63fba7da5ed8e60ff7d135bb051e6dd796c83767ed1e8d51a5` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x0` / `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | EFFECT_TRACK /`2E3` | `0x5F2D0` | 192 | `5f2cd77236112820cd2a2a1066ac1076bb51730e6bf8ac7735f5ed983bfe5486` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x0` / `972d67ebeeb8eaebb13954236841b99036aa5b9801508c8575174a5a52d2d87e` | EFFECT_TRACK /`2E3` | `0x5F3A8` | 192 | `4c1ee585ac2a1812a276d603629b9290ce88aaf30fadef9b0a182e2323a89007` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x5ADD8` | 8704 | `a6130b5a3b70d796b5fe07224677f8bb0af865f329171fbf72a0eb1cd55cf2b3` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x5CFF0` | 8704 | `f0a6bd773109f521ca70f0a5df454dd7f1e5f33034b13266ddcf753eefae6286` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x5F6A0` | 8704 | `b2f5b284cc6c42c22da9c5377a73a597f9b956da8a73a5e3d88eb2f28b5bfdc3` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x618B8` | 8704 | `231477bf7ed02ea6d132acd41e6fdaa2a93d97ba8cf83387d79a5ada4b84a273` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x63F68` | 8704 | `71dec9cc35a29e2c8d9327a3a99740dad54ebbad79f0ef10a93e863cccec3d5e` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x66180` | 8704 | `a324f1476da3a9f01ab0c7666454cec6d26755a7b4ad5aba8fc61190c2dda2f8` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x68830` | 8704 | `b703a2da5c92bc1659db64089432d0b18e23a360db8c06b27a64102166c8eebd` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x6AA48` | 8704 | `b7a8ec403702516ece7d11349f2456245cdeaa21f30579d4a8b6a047d7b52d11` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x6D0F8` | 8704 | `94768f829bce36fcef0043892438655aa230bce02af92897070128e2f451af82` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x6F310` | 8704 | `5a5ea56114fe46057c0239a6de2f6d92037977f8893b85dbd874def9e444ad00` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x71528` | 8704 | `c3fc934557cb1fe9f9a6555b181e9674853e5ca157fc4c6d9504f4c9afec6478` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x73740` | 8704 | `ed2d292f3405bdaaced7421cfbf4e9b0de19f18a7f2d8868462b6b2528521af4` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_EPL /`2E0` | `0x75958` | 672 | `bb33f3f29210322a6d150a1f41fb1a3aabc32ee7497579d9e68634471ac28c72` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_TRACK /`2E3` | `0x5F208` | 1152 | `046721be22ca8fb404d2af6c49d09f8957909bc1acace04be44dbf70f290c380` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_TRACK /`2E3` | `0x63AD0` | 1152 | `68c9f6388e027542e017caa85da9c2ed04bbce8c4677858f1f27e5ca67ba1677` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_TRACK /`2E3` | `0x68398` | 1152 | `998c90d543c537a36b3a10877b21c6682944b882534afe02c24e049dc8b2bf6b` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x0` / `d1c38a6305f95bc2388597f7c0064ab6432f7d9493adcc8e59a1ca7a15e692c2` | EFFECT_TRACK /`2E3` | `0x6CC60` | 1152 | `04b1357faae10c513e3c51613c1f8d4f02b95d9064ec19d1010faa390e369e38` |
| standalone-AMD | `data.cpk::model/persona/ps0D1.AMD` | `0x0` / `ee171000ef8df59a4dd0b4b030cde7917889cdb7a4dcfa49062c9eeb4561ef7f` | EFFECT_EPL /`2E0` | `0x53F48` | 672 | `873ab46589602dc00a79eab998d0a0a719f844b4c06cd74cb3d64743df04f110` |
| standalone-AMD | `data.cpk::model/persona/ps0D1.AMD` | `0x0` / `ee171000ef8df59a4dd0b4b030cde7917889cdb7a4dcfa49062c9eeb4561ef7f` | EFFECT_TRACK /`2E3` | `0x53E18` | 128 | `1c49f8391d5f6a036d5e5003c46c9815abeee02878dc9943227307c371cf1bf6` |
| standalone-AMD | `data.cpk::model/persona/ps0D1.AMD` | `0x0` / `ee171000ef8df59a4dd0b4b030cde7917889cdb7a4dcfa49062c9eeb4561ef7f` | EFFECT_TRACK /`2E3` | `0x53EB0` | 128 | `153242b477ecea8dc92b9cb63de0a255a77d0244c62c7bf57fb06530f867ea08` |
| standalone-AMD | `data.cpk::model/persona/ps0D2.AMD` | `0x0` / `d56a2f6810f29949e28fe4490afe73bdfa5dea534cdbeeef95a79f3f889e95a3` | EFFECT_EPL /`2E0` | `0x4B6A8` | 672 | `7176d5ce3c9ba15116933f4cc46f93028ca6704282ffd150cc516e8ff7c1b277` |
| standalone-AMD | `data.cpk::model/persona/ps0D2.AMD` | `0x0` / `d56a2f6810f29949e28fe4490afe73bdfa5dea534cdbeeef95a79f3f889e95a3` | EFFECT_TRACK /`2E3` | `0x4B578` | 128 | `5c543ae3a3627daafcdee649ae170f3441dea25cf32662a46c5f0c981d262024` |
| standalone-AMD | `data.cpk::model/persona/ps0D2.AMD` | `0x0` / `d56a2f6810f29949e28fe4490afe73bdfa5dea534cdbeeef95a79f3f889e95a3` | EFFECT_TRACK /`2E3` | `0x4B610` | 128 | `7e6abe42c02c236100744de16aa72182fa1a7136a1ad0d69cebe2f03d504c915` |
| standalone-AMD | `data.cpk::model/persona/ps0D4.AMD` | `0x0` / `7828094305d072344dbe3e5eb021bfb2724d997e144b875543c9e7ed42626ae9` | EFFECT_EPL /`2E0` | `0x42DB8` | 672 | `0bcc9c0a4d2108c20afad026888f33952d7d969ad50afff1b5d3877736606cf1` |
| standalone-AMD | `data.cpk::model/persona/ps0D5.AMD` | `0x0` / `2a1a35784570fe7cd8f4090ab72f0abaed79903b957292948dc6c9770295b79c` | EFFECT_EPL /`2E0` | `0x561E8` | 672 | `5009920a7f39eb0361a4cf51e2e8decd591a9277d28320ccc45bf2e533d237dd` |
| standalone-AMD | `data.cpk::model/persona/ps0D5.AMD` | `0x0` / `2a1a35784570fe7cd8f4090ab72f0abaed79903b957292948dc6c9770295b79c` | EFFECT_TRACK /`2E3` | `0x560B8` | 128 | `7444f714be560693872529fe18025ba2c0da19ae99627160a19d4259075c383a` |
| standalone-AMD | `data.cpk::model/persona/ps0D5.AMD` | `0x0` / `2a1a35784570fe7cd8f4090ab72f0abaed79903b957292948dc6c9770295b79c` | EFFECT_TRACK /`2E3` | `0x56150` | 128 | `65afbb971fdff4f17dadf604a669c4e2267ff285f494a182392045138ca2abe8` |
| standalone-AMD | `data.cpk::model/persona/ps0E0.AMD` | `0x0` / `a8c46fe91c80fa2407a918a83e0ec8ad343de860d4ec9dd4abf4fa360549de35` | EFFECT_TRACK /`2E3` | `0x47758` | 128 | `d25ba9f111acd6a4aca3daefc42bb57c40a8ef2f63075d73071bb13f946a16e1` |
| standalone-AMD | `data.cpk::model/persona/ps0E0.AMD` | `0x0` / `a8c46fe91c80fa2407a918a83e0ec8ad343de860d4ec9dd4abf4fa360549de35` | EFFECT_TRACK /`2E3` | `0x477F0` | 128 | `96314f7900b15294e8f531ff4248b2786b269253bf1e822be27880b75df798b8` |
| standalone-AMD | `data.cpk::model/persona/ps0E9.AMD` | `0x0` / `f3442c6eb147522ad26c318f2d1aaec1088a435cd23b458dc30f5a407998a1ab` | EFFECT_EPL /`2E2` | `0x39858` | 18144 | `b0221ecf2d94deeed219fab573265e373a8b07cf803c9a92fd9244030993c797` |
| standalone-AMD | `data.cpk::model/persona/ps0E9.AMD` | `0x0` / `f3442c6eb147522ad26c318f2d1aaec1088a435cd23b458dc30f5a407998a1ab` | EFFECT_TRACK /`2E3` | `0x3DF50` | 128 | `149494209be5be518d4eae88bdb53c2ba101ef134bcad033dd8eb68d13b2b608` |
| standalone-AMD | `data.cpk::model/persona/ps0E9.AMD` | `0x0` / `f3442c6eb147522ad26c318f2d1aaec1088a435cd23b458dc30f5a407998a1ab` | EFFECT_TRACK /`2E3` | `0x3DFE8` | 128 | `7abb17360a2ae118ed54dfad9c85ac6ba1a70673713f8d4d817a4cee7adda912` |
| standalone-AMD | `data.cpk::model/persona/ps0EE.AMD` | `0x0` / `1cd5ea10d4ee2ad5c6c4c0878d3fcc2373dc89511038da1f3f0abe92a0bf8da4` | EFFECT_EPL /`2E2` | `0x324D8` | 8992 | `1ff8e053eb66c0b7c8ac544389b8e9651414875ef70ac7dcaea226fd8d349f4f` |
| standalone-AMD | `data.cpk::model/persona/ps0F6.AMD` | `0x0` / `89766e96e983a0cfe8d2c752efa2f9592378c47b4682866b25524331c7a6e2be` | EFFECT_EPL /`2E2` | `0x343F8` | 672 | `aa5d3bb2096c79e2c5352b19a0d7df511c2122a88e9fbff926883ccad41b2bd0` |
| standalone-AMD | `data.cpk::model/persona/ps0F6.AMD` | `0x0` / `89766e96e983a0cfe8d2c752efa2f9592378c47b4682866b25524331c7a6e2be` | EFFECT_EPL /`2E2` | `0x346B0` | 672 | `d3a99a9a1debc728738cfedf91c06770aee859f27d215034fa212c4506b8a453` |
| standalone-AMD | `data.cpk::model/symbol/es001.AMD` | `0x0` / `d9c626622cf668dfc911b927a87271e0e500f8b7aae4f09d6d3e26526d21dd36` | EFFECT_EPL /`2E2` | `0x2FC18` | 6976 | `84c2808841918d891088762606c7da9a65283fa1866b8f28b631f09fe9266b35` |
| standalone-AMD | `data.cpk::model/symbol/es002.AMD` | `0x0` / `4fdfc2a17840523d528058672ce86767be088cdde1cdcea4b9e09a1d9bad1518` | EFFECT_EPL /`2E2` | `0x2EFB8` | 6976 | `84c2808841918d891088762606c7da9a65283fa1866b8f28b631f09fe9266b35` |
| standalone-AMD | `data.cpk::model/weapon/wp001.AMD` | `0x0` / `e3426baa3fbe4774c135a95d1381c509a0bb64e38160407bfc7a329c14457b82` | EFFECT_TRACK /`2E3` | `0x4098` | 128 | `60f9ff485720d7694f5f2231b63d857365a5982dfe5b56173eaf827c8db394a5` |
| standalone-AMD | `data.cpk::model/weapon/wp001.AMD` | `0x0` / `e3426baa3fbe4774c135a95d1381c509a0bb64e38160407bfc7a329c14457b82` | EFFECT_TRACK /`2E3` | `0x4130` | 256 | `b4743b85b2e420b4cc73afba1611db0818e5cf4d592b41ca4c090398cab01165` |
| standalone-AMD | `data.cpk::model/weapon/wp002.AMD` | `0x0` / `82552ac6ba1421c9281ec28aeea0df292ca9b4ca38a84148c0214592ade53bcd` | EFFECT_TRACK /`2E3` | `0x4098` | 128 | `0550416b78c91903949869fccdd799fd8f61e4c8574716254e8531eb6584f24c` |
| standalone-AMD | `data.cpk::model/weapon/wp002.AMD` | `0x0` / `82552ac6ba1421c9281ec28aeea0df292ca9b4ca38a84148c0214592ade53bcd` | EFFECT_TRACK /`2E3` | `0x4130` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp003.AMD` | `0x0` / `ef8627445cdf81ffcb286146692a9326683778639d4a7f80ccebb63a57b03137` | EFFECT_TRACK /`2E3` | `0x4198` | 128 | `29d58fe2ebfe919b3922b5baa9e741e240497b155363a6172876d479fb1e853a` |
| standalone-AMD | `data.cpk::model/weapon/wp003.AMD` | `0x0` / `ef8627445cdf81ffcb286146692a9326683778639d4a7f80ccebb63a57b03137` | EFFECT_TRACK /`2E3` | `0x4230` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp004.AMD` | `0x0` / `06e0173187c10360b574959bc2d53dcade7f80c955bce0d5ed9e11d50586de14` | EFFECT_TRACK /`2E3` | `0x4F98` | 128 | `0550416b78c91903949869fccdd799fd8f61e4c8574716254e8531eb6584f24c` |
| standalone-AMD | `data.cpk::model/weapon/wp004.AMD` | `0x0` / `06e0173187c10360b574959bc2d53dcade7f80c955bce0d5ed9e11d50586de14` | EFFECT_TRACK /`2E3` | `0x5030` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp005.AMD` | `0x0` / `061fa3e1fd94ed699ffe78d72259a96a4a0d40dc9437d45d62a1c6e0bc1a3c3f` | EFFECT_TRACK /`2E3` | `0x34F8` | 128 | `c5316163556589ef055df69e9e3ee31963eba2e6d63bd49721807b8b6f79902f` |
| standalone-AMD | `data.cpk::model/weapon/wp005.AMD` | `0x0` / `061fa3e1fd94ed699ffe78d72259a96a4a0d40dc9437d45d62a1c6e0bc1a3c3f` | EFFECT_TRACK /`2E3` | `0x3590` | 256 | `49fdc87ac28d1429b486cfd686fd852223a97243d2f4118e986083ac986e3024` |
| standalone-AMD | `data.cpk::model/weapon/wp006.AMD` | `0x0` / `2bc15d46c4f81136e9dd9e330ba08be29f0319dbde9b31c4cea978574d97be4c` | EFFECT_TRACK /`2E3` | `0x46D8` | 128 | `b4061c40579182953ff57d81490021b970846701f57f6d9b9ff775d2dd65d60c` |
| standalone-AMD | `data.cpk::model/weapon/wp006.AMD` | `0x0` / `2bc15d46c4f81136e9dd9e330ba08be29f0319dbde9b31c4cea978574d97be4c` | EFFECT_TRACK /`2E3` | `0x4770` | 256 | `b1116bc68ff3ec678724118c529ffcf9d9e7d6a463efea7d11537bc465f476a3` |
| standalone-AMD | `data.cpk::model/weapon/wp007.AMD` | `0x0` / `2bc15d46c4f81136e9dd9e330ba08be29f0319dbde9b31c4cea978574d97be4c` | EFFECT_TRACK /`2E3` | `0x46D8` | 128 | `b4061c40579182953ff57d81490021b970846701f57f6d9b9ff775d2dd65d60c` |
| standalone-AMD | `data.cpk::model/weapon/wp007.AMD` | `0x0` / `2bc15d46c4f81136e9dd9e330ba08be29f0319dbde9b31c4cea978574d97be4c` | EFFECT_TRACK /`2E3` | `0x4770` | 256 | `b1116bc68ff3ec678724118c529ffcf9d9e7d6a463efea7d11537bc465f476a3` |
| standalone-AMD | `data.cpk::model/weapon/wp008.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp008.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp009.AMD` | `0x0` / `160500ab10a725440682bac6c0bb2f7475d32baf54927194d4345cfab281e649` | EFFECT_TRACK /`2E3` | `0x4418` | 128 | `0550416b78c91903949869fccdd799fd8f61e4c8574716254e8531eb6584f24c` |
| standalone-AMD | `data.cpk::model/weapon/wp009.AMD` | `0x0` / `160500ab10a725440682bac6c0bb2f7475d32baf54927194d4345cfab281e649` | EFFECT_TRACK /`2E3` | `0x44B0` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp00A.AMD` | `0x0` / `a17e1c461fdd559816f6c37cb72bb375217e035531618386e9a162086cbaf331` | EFFECT_TRACK /`2E3` | `0x46D8` | 128 | `f12352b14927cece41d96177eec8d06f0e954f4ce801413b9906b74072e7c1f3` |
| standalone-AMD | `data.cpk::model/weapon/wp00A.AMD` | `0x0` / `a17e1c461fdd559816f6c37cb72bb375217e035531618386e9a162086cbaf331` | EFFECT_TRACK /`2E3` | `0x4770` | 256 | `653abe31e09dd819b120fcc9b320e9582279f6efd3645c165a793c79c1602867` |
| standalone-AMD | `data.cpk::model/weapon/wp00B.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp00B.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp00C.AMD` | `0x0` / `50ef2bb04e0cfbb3fb7b9935b7b35470b65ee105123dbfa6a7b9d6846617902b` | EFFECT_TRACK /`2E3` | `0x4478` | 128 | `ef24935d60236ca03e02969d3279e26e858cfc3818e324404a09e9121804542a` |
| standalone-AMD | `data.cpk::model/weapon/wp00C.AMD` | `0x0` / `50ef2bb04e0cfbb3fb7b9935b7b35470b65ee105123dbfa6a7b9d6846617902b` | EFFECT_TRACK /`2E3` | `0x4510` | 256 | `d78ed4b8b0149bd60f7eb1f2f7311fdc4cf69f3083be624ec583c9e521322a0f` |
| standalone-AMD | `data.cpk::model/weapon/wp00D.AMD` | `0x0` / `5e14953b1821cc256ad5aec39454bf5a070c05aed1827da2645fe9bee0b85be2` | EFFECT_TRACK /`2E3` | `0x4838` | 128 | `c5f0bd194777ac9fd9e042f95abc955190ac6fd581118f4148c800a14bda1667` |
| standalone-AMD | `data.cpk::model/weapon/wp00D.AMD` | `0x0` / `5e14953b1821cc256ad5aec39454bf5a070c05aed1827da2645fe9bee0b85be2` | EFFECT_TRACK /`2E3` | `0x48D0` | 256 | `732c92b3c27682ea09665114d87b71ba19ad262bc4fcd2ba22c5fb74ea2ff6de` |
| standalone-AMD | `data.cpk::model/weapon/wp00E.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp00E.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp00F.AMD` | `0x0` / `160500ab10a725440682bac6c0bb2f7475d32baf54927194d4345cfab281e649` | EFFECT_TRACK /`2E3` | `0x4418` | 128 | `0550416b78c91903949869fccdd799fd8f61e4c8574716254e8531eb6584f24c` |
| standalone-AMD | `data.cpk::model/weapon/wp00F.AMD` | `0x0` / `160500ab10a725440682bac6c0bb2f7475d32baf54927194d4345cfab281e649` | EFFECT_TRACK /`2E3` | `0x44B0` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp010.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp010.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp011.AMD` | `0x0` / `50ef2bb04e0cfbb3fb7b9935b7b35470b65ee105123dbfa6a7b9d6846617902b` | EFFECT_TRACK /`2E3` | `0x4478` | 128 | `ef24935d60236ca03e02969d3279e26e858cfc3818e324404a09e9121804542a` |
| standalone-AMD | `data.cpk::model/weapon/wp011.AMD` | `0x0` / `50ef2bb04e0cfbb3fb7b9935b7b35470b65ee105123dbfa6a7b9d6846617902b` | EFFECT_TRACK /`2E3` | `0x4510` | 256 | `d78ed4b8b0149bd60f7eb1f2f7311fdc4cf69f3083be624ec583c9e521322a0f` |
| standalone-AMD | `data.cpk::model/weapon/wp012.AMD` | `0x0` / `bd73a04f433c4a956a6f97fff40d34077ccf49d37c5dce4e13f6e2a5297ce073` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `bce918536ebc31fe3e64e9d269572cdc3472de04b5592c32fe0e310fbcb5752a` |
| standalone-AMD | `data.cpk::model/weapon/wp012.AMD` | `0x0` / `bd73a04f433c4a956a6f97fff40d34077ccf49d37c5dce4e13f6e2a5297ce073` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `ae2fac990e3c1fc57393303e60f7499c42a00a2d4bdd3ed99417618b42def6e4` |
| standalone-AMD | `data.cpk::model/weapon/wp013.AMD` | `0x0` / `160500ab10a725440682bac6c0bb2f7475d32baf54927194d4345cfab281e649` | EFFECT_TRACK /`2E3` | `0x4418` | 128 | `0550416b78c91903949869fccdd799fd8f61e4c8574716254e8531eb6584f24c` |
| standalone-AMD | `data.cpk::model/weapon/wp013.AMD` | `0x0` / `160500ab10a725440682bac6c0bb2f7475d32baf54927194d4345cfab281e649` | EFFECT_TRACK /`2E3` | `0x44B0` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp014.AMD` | `0x0` / `77d56d570cb5e4066492c74a4213cc55cf055c4209617de38deaef48067a1e61` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `bce918536ebc31fe3e64e9d269572cdc3472de04b5592c32fe0e310fbcb5752a` |
| standalone-AMD | `data.cpk::model/weapon/wp014.AMD` | `0x0` / `77d56d570cb5e4066492c74a4213cc55cf055c4209617de38deaef48067a1e61` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp015.AMD` | `0x0` / `5e14953b1821cc256ad5aec39454bf5a070c05aed1827da2645fe9bee0b85be2` | EFFECT_TRACK /`2E3` | `0x4838` | 128 | `c5f0bd194777ac9fd9e042f95abc955190ac6fd581118f4148c800a14bda1667` |
| standalone-AMD | `data.cpk::model/weapon/wp015.AMD` | `0x0` / `5e14953b1821cc256ad5aec39454bf5a070c05aed1827da2645fe9bee0b85be2` | EFFECT_TRACK /`2E3` | `0x48D0` | 256 | `732c92b3c27682ea09665114d87b71ba19ad262bc4fcd2ba22c5fb74ea2ff6de` |
| standalone-AMD | `data.cpk::model/weapon/wp016.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp016.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp017.AMD` | `0x0` / `d26929ca67b83bbdf7b78c7438bb92e4eb88c3da3e203558acdca525d5c5eb43` | EFFECT_TRACK /`2E3` | `0x4478` | 128 | `184c0957fb007c328391b57e1f6be5ebe4fcbce46fcee99809ccbee08fadbfe0` |
| standalone-AMD | `data.cpk::model/weapon/wp017.AMD` | `0x0` / `d26929ca67b83bbdf7b78c7438bb92e4eb88c3da3e203558acdca525d5c5eb43` | EFFECT_TRACK /`2E3` | `0x4510` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp018.AMD` | `0x0` / `b38d9310fc276b7fe5b56394ce300a22876787ce796b9f57135e6624e6bf41e9` | EFFECT_TRACK /`2E3` | `0x4CF8` | 128 | `88f9979ab9ced515ec3e5cdf5c76e83cd183bd9109b5343badbbaa5c5d7032b8` |
| standalone-AMD | `data.cpk::model/weapon/wp018.AMD` | `0x0` / `b38d9310fc276b7fe5b56394ce300a22876787ce796b9f57135e6624e6bf41e9` | EFFECT_TRACK /`2E3` | `0x4D90` | 256 | `8e83c3ae87d2d46b81406eab9961400bbae169116f13f3a35cda5bd22805a8a5` |
| standalone-AMD | `data.cpk::model/weapon/wp019.AMD` | `0x0` / `349f8c8ea12d2734f13faaec187f9a4b00c74752c3352f79663121e3f08be354` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `ab46b2f5dd7a800204c46d1ddca98794b4dcb0bb04baaea3190782baaa2c1294` |
| standalone-AMD | `data.cpk::model/weapon/wp019.AMD` | `0x0` / `349f8c8ea12d2734f13faaec187f9a4b00c74752c3352f79663121e3f08be354` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp01A.AMD` | `0x0` / `2ca89be83a2b42662b4e708ad0a844de1742f167f27f4c9bc8312c468a5df755` | EFFECT_TRACK /`2E3` | `0x4438` | 128 | `52f4e9a9349c0f261fda034a276c8ce93ede0616c2bf2cc2060fb1b71c029fe6` |
| standalone-AMD | `data.cpk::model/weapon/wp01A.AMD` | `0x0` / `2ca89be83a2b42662b4e708ad0a844de1742f167f27f4c9bc8312c468a5df755` | EFFECT_TRACK /`2E3` | `0x44D0` | 256 | `0c5e102f58ccc3887c7c8997c4b64c33431ab4b105682b92493b706ded262015` |
| standalone-AMD | `data.cpk::model/weapon/wp01B.AMD` | `0x0` / `f96b2b4ef6f5fb1c9aed6a78e7292c4716bde52e9a1a4a2b170eed85b31e0662` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp01B.AMD` | `0x0` / `f96b2b4ef6f5fb1c9aed6a78e7292c4716bde52e9a1a4a2b170eed85b31e0662` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp01C.AMD` | `0x0` / `6e033f751275fdc1672f5b3041d9bf51f446c1bb435b4bdfb02befdd8c786558` | EFFECT_TRACK /`2E3` | `0x4CF8` | 128 | `0361b355b823ffaed44e46701e968877f19c6910ac341787588cbf852c78fb35` |
| standalone-AMD | `data.cpk::model/weapon/wp01C.AMD` | `0x0` / `6e033f751275fdc1672f5b3041d9bf51f446c1bb435b4bdfb02befdd8c786558` | EFFECT_TRACK /`2E3` | `0x4D90` | 256 | `8e83c3ae87d2d46b81406eab9961400bbae169116f13f3a35cda5bd22805a8a5` |
| standalone-AMD | `data.cpk::model/weapon/wp01D.AMD` | `0x0` / `a2fa678d57d0a08f6a2b9f62b3d15d9177573e940c89b43a76f95bd658320fdc` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `b622e6e8f2c669398760e0c3bf09a7954d3107c96399c04cefd05e2f8c8ef9ea` |
| standalone-AMD | `data.cpk::model/weapon/wp01D.AMD` | `0x0` / `a2fa678d57d0a08f6a2b9f62b3d15d9177573e940c89b43a76f95bd658320fdc` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp01E.AMD` | `0x0` / `ffc6326ebe0cc1059f3b75e2c40513d125c548efa1cd8f73eafed99f17b08e7e` | EFFECT_TRACK /`2E3` | `0x4438` | 128 | `c57febb5edbad85b1906abde09539c727efb262d3f4fd523eb76e5ca66d096e8` |
| standalone-AMD | `data.cpk::model/weapon/wp01E.AMD` | `0x0` / `ffc6326ebe0cc1059f3b75e2c40513d125c548efa1cd8f73eafed99f17b08e7e` | EFFECT_TRACK /`2E3` | `0x44D0` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp01F.AMD` | `0x0` / `a2fa678d57d0a08f6a2b9f62b3d15d9177573e940c89b43a76f95bd658320fdc` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `b622e6e8f2c669398760e0c3bf09a7954d3107c96399c04cefd05e2f8c8ef9ea` |
| standalone-AMD | `data.cpk::model/weapon/wp01F.AMD` | `0x0` / `a2fa678d57d0a08f6a2b9f62b3d15d9177573e940c89b43a76f95bd658320fdc` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp020.AMD` | `0x0` / `a2fa678d57d0a08f6a2b9f62b3d15d9177573e940c89b43a76f95bd658320fdc` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `b622e6e8f2c669398760e0c3bf09a7954d3107c96399c04cefd05e2f8c8ef9ea` |
| standalone-AMD | `data.cpk::model/weapon/wp020.AMD` | `0x0` / `a2fa678d57d0a08f6a2b9f62b3d15d9177573e940c89b43a76f95bd658320fdc` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp021.AMD` | `0x0` / `fe931a08e3b4b1d140b20287f48faa56820edaf4cc0c86b0981de7d15ba52138` | EFFECT_TRACK /`2E3` | `0x4838` | 128 | `e12507c67977812afc83538f9e017009d9fc4377e16de6a1c2bd767e86fc001b` |
| standalone-AMD | `data.cpk::model/weapon/wp021.AMD` | `0x0` / `fe931a08e3b4b1d140b20287f48faa56820edaf4cc0c86b0981de7d15ba52138` | EFFECT_TRACK /`2E3` | `0x48D0` | 256 | `732c92b3c27682ea09665114d87b71ba19ad262bc4fcd2ba22c5fb74ea2ff6de` |
| standalone-AMD | `data.cpk::model/weapon/wp022.AMD` | `0x0` / `2a33ac40608c9d799f6c4ddccef9f389c004fea0bce9b88af7ad4fee88a81f9e` | EFFECT_TRACK /`2E3` | `0x48D8` | 128 | `c5316163556589ef055df69e9e3ee31963eba2e6d63bd49721807b8b6f79902f` |
| standalone-AMD | `data.cpk::model/weapon/wp022.AMD` | `0x0` / `2a33ac40608c9d799f6c4ddccef9f389c004fea0bce9b88af7ad4fee88a81f9e` | EFFECT_TRACK /`2E3` | `0x4970` | 256 | `49fdc87ac28d1429b486cfd686fd852223a97243d2f4118e986083ac986e3024` |
| standalone-AMD | `data.cpk::model/weapon/wp023.AMD` | `0x0` / `7c3e4f84086770b2adf003797eef1cc2a6daf4dc7d9ca2d6a25db39391332bdb` | EFFECT_TRACK /`2E3` | `0x4BD8` | 128 | `9ce2cf7b9a8419f43bfd83f086c90a3b23eb2fc856f96c73c7dc2a57ff591cf5` |
| standalone-AMD | `data.cpk::model/weapon/wp023.AMD` | `0x0` / `7c3e4f84086770b2adf003797eef1cc2a6daf4dc7d9ca2d6a25db39391332bdb` | EFFECT_TRACK /`2E3` | `0x4C70` | 256 | `65f3df1f7ef89469a0993acd3762b8cf5ce64ad53e65abde1ba6e0384a611c14` |
| standalone-AMD | `data.cpk::model/weapon/wp024.AMD` | `0x0` / `3415f65325ae55751f3b7c191c2d05e9dc38a256b1d4b7778bcb8de13ba602bb` | EFFECT_TRACK /`2E3` | `0x7978` | 128 | `3685fa19aef6b0838eba816ec49db464a763dd6d80352a332c86ffcdbde51b48` |
| standalone-AMD | `data.cpk::model/weapon/wp024.AMD` | `0x0` / `3415f65325ae55751f3b7c191c2d05e9dc38a256b1d4b7778bcb8de13ba602bb` | EFFECT_TRACK /`2E3` | `0x7A10` | 256 | `edc425e815c5ff67615f9788feaaa0fca581df3e262f711d9ea136a911444054` |
| standalone-AMD | `data.cpk::model/weapon/wp027_L.AMD` | `0x0` / `1bb0f47bbe4a8934e5a35e8f99ed07780e5feec9197b4f2adf9745fb5aafc337` | EFFECT_TRACK /`2E3` | `0x4298` | 128 | `ab15a06efbb13bd00e736f2beb170fae434ba365d7fa45d9b429a4f7caa37b3b` |
| standalone-AMD | `data.cpk::model/weapon/wp027_L.AMD` | `0x0` / `1bb0f47bbe4a8934e5a35e8f99ed07780e5feec9197b4f2adf9745fb5aafc337` | EFFECT_TRACK /`2E3` | `0x4330` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp027_R.AMD` | `0x0` / `d53ef67c7a367ce50cdb552c46ec74cbac5fb4c0cd330b94ac3912aadbe899a3` | EFFECT_TRACK /`2E3` | `0x4298` | 128 | `24344045eff7b46b00f3ac5dba5008ff4f9e662bed0c657cee47d9da70d25629` |
| standalone-AMD | `data.cpk::model/weapon/wp027_R.AMD` | `0x0` / `d53ef67c7a367ce50cdb552c46ec74cbac5fb4c0cd330b94ac3912aadbe899a3` | EFFECT_TRACK /`2E3` | `0x4330` | 192 | `a5d2850b93c9c78fb3501fe195aa8e644697b214e4f4ecaa728b70234f1c1d3b` |
| standalone-AMD | `data.cpk::model/weapon/wp028_L.AMD` | `0x0` / `1bb0f47bbe4a8934e5a35e8f99ed07780e5feec9197b4f2adf9745fb5aafc337` | EFFECT_TRACK /`2E3` | `0x4298` | 128 | `ab15a06efbb13bd00e736f2beb170fae434ba365d7fa45d9b429a4f7caa37b3b` |
| standalone-AMD | `data.cpk::model/weapon/wp028_L.AMD` | `0x0` / `1bb0f47bbe4a8934e5a35e8f99ed07780e5feec9197b4f2adf9745fb5aafc337` | EFFECT_TRACK /`2E3` | `0x4330` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp028_R.AMD` | `0x0` / `d53ef67c7a367ce50cdb552c46ec74cbac5fb4c0cd330b94ac3912aadbe899a3` | EFFECT_TRACK /`2E3` | `0x4298` | 128 | `24344045eff7b46b00f3ac5dba5008ff4f9e662bed0c657cee47d9da70d25629` |
| standalone-AMD | `data.cpk::model/weapon/wp028_R.AMD` | `0x0` / `d53ef67c7a367ce50cdb552c46ec74cbac5fb4c0cd330b94ac3912aadbe899a3` | EFFECT_TRACK /`2E3` | `0x4330` | 192 | `a5d2850b93c9c78fb3501fe195aa8e644697b214e4f4ecaa728b70234f1c1d3b` |
| standalone-AMD | `data.cpk::model/weapon/wp029_L.AMD` | `0x0` / `1bb0f47bbe4a8934e5a35e8f99ed07780e5feec9197b4f2adf9745fb5aafc337` | EFFECT_TRACK /`2E3` | `0x4298` | 128 | `ab15a06efbb13bd00e736f2beb170fae434ba365d7fa45d9b429a4f7caa37b3b` |
| standalone-AMD | `data.cpk::model/weapon/wp029_L.AMD` | `0x0` / `1bb0f47bbe4a8934e5a35e8f99ed07780e5feec9197b4f2adf9745fb5aafc337` | EFFECT_TRACK /`2E3` | `0x4330` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp029_R.AMD` | `0x0` / `d53ef67c7a367ce50cdb552c46ec74cbac5fb4c0cd330b94ac3912aadbe899a3` | EFFECT_TRACK /`2E3` | `0x4298` | 128 | `24344045eff7b46b00f3ac5dba5008ff4f9e662bed0c657cee47d9da70d25629` |
| standalone-AMD | `data.cpk::model/weapon/wp029_R.AMD` | `0x0` / `d53ef67c7a367ce50cdb552c46ec74cbac5fb4c0cd330b94ac3912aadbe899a3` | EFFECT_TRACK /`2E3` | `0x4330` | 192 | `a5d2850b93c9c78fb3501fe195aa8e644697b214e4f4ecaa728b70234f1c1d3b` |
| standalone-AMD | `data.cpk::model/weapon/wp02A_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp02A_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4110` | 128 | `2b2d8d6bf6c30accc4a34e7cae7403ace06eb8eb5d02489e6a6b7cd703f631f2` |
| standalone-AMD | `data.cpk::model/weapon/wp02A_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp02A_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4110` | 192 | `f2c434cebc0c85adf6804b0cd45ce002da56883b1206ed8179fe92c21e5b2ee4` |
| standalone-AMD | `data.cpk::model/weapon/wp02B_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp02B_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp02B_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp02B_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp02C_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp02C_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp02C_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp02C_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp02D_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp02D_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4610` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp02D_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp02D_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4610` | 192 | `36bca59f39e7593f9771ef2c88a5030de2ead679fc56a006d33fe0203c6d7843` |
| standalone-AMD | `data.cpk::model/weapon/wp02E_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp02E_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4110` | 128 | `2b2d8d6bf6c30accc4a34e7cae7403ace06eb8eb5d02489e6a6b7cd703f631f2` |
| standalone-AMD | `data.cpk::model/weapon/wp02E_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp02E_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4110` | 192 | `f2c434cebc0c85adf6804b0cd45ce002da56883b1206ed8179fe92c21e5b2ee4` |
| standalone-AMD | `data.cpk::model/weapon/wp02F_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp02F_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp02F_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp02F_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp030_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp030_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp030_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp030_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp031_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp031_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4610` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp031_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp031_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4610` | 192 | `36bca59f39e7593f9771ef2c88a5030de2ead679fc56a006d33fe0203c6d7843` |
| standalone-AMD | `data.cpk::model/weapon/wp032_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp032_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4110` | 128 | `2b2d8d6bf6c30accc4a34e7cae7403ace06eb8eb5d02489e6a6b7cd703f631f2` |
| standalone-AMD | `data.cpk::model/weapon/wp032_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp032_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4110` | 192 | `f2c434cebc0c85adf6804b0cd45ce002da56883b1206ed8179fe92c21e5b2ee4` |
| standalone-AMD | `data.cpk::model/weapon/wp033_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp033_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp033_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp033_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp034_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp034_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4110` | 128 | `2b2d8d6bf6c30accc4a34e7cae7403ace06eb8eb5d02489e6a6b7cd703f631f2` |
| standalone-AMD | `data.cpk::model/weapon/wp034_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp034_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4110` | 192 | `f2c434cebc0c85adf6804b0cd45ce002da56883b1206ed8179fe92c21e5b2ee4` |
| standalone-AMD | `data.cpk::model/weapon/wp035_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp035_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp035_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp035_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp036_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp036_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4110` | 128 | `2b2d8d6bf6c30accc4a34e7cae7403ace06eb8eb5d02489e6a6b7cd703f631f2` |
| standalone-AMD | `data.cpk::model/weapon/wp036_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp036_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4110` | 192 | `f2c434cebc0c85adf6804b0cd45ce002da56883b1206ed8179fe92c21e5b2ee4` |
| standalone-AMD | `data.cpk::model/weapon/wp037_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp037_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp037_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp037_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp038_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp038_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp038_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp038_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp039_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp039_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4610` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp039_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp039_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4610` | 192 | `36bca59f39e7593f9771ef2c88a5030de2ead679fc56a006d33fe0203c6d7843` |
| standalone-AMD | `data.cpk::model/weapon/wp03A_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp03A_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp03A_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp03A_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp03B_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp03B_L.AMD` | `0x0` / `b70d9bf57e44ddd99976c77be30c3634b865bfce2e2654e307bcd957032cfe94` | EFFECT_TRACK /`2E3` | `0x4430` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp03B_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4398` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp03B_R.AMD` | `0x0` / `7269bbe1c0344122a5fb0da284eb861c8b62c0751582a63f4cdb5cc4626bcb8c` | EFFECT_TRACK /`2E3` | `0x4430` | 192 | `ad1e37858ed08d185324f1cc5c95dcf66d0c59594f279ff4a68a89e5a5f37483` |
| standalone-AMD | `data.cpk::model/weapon/wp03C_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `cefcfeb86fb2d268879fea92227a1d251c97248a0105f7172ba4002dc442dc2b` |
| standalone-AMD | `data.cpk::model/weapon/wp03C_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x4450` | 128 | `63a9756d6003fde41d823ae6e22071096c6bf1eff3e3c789336ee1712073354a` |
| standalone-AMD | `data.cpk::model/weapon/wp03C_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `d21f41b39b9b7bf2e42a08bcf595679a67a6a9902a8e45286f08298834ae8c0d` |
| standalone-AMD | `data.cpk::model/weapon/wp03C_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x4450` | 192 | `3742495af0740fd9501d707204a9d629c68dd772e6ef5136eb177ef410d75c41` |
| standalone-AMD | `data.cpk::model/weapon/wp03D_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp03D_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4610` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp03D_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp03D_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4610` | 192 | `36bca59f39e7593f9771ef2c88a5030de2ead679fc56a006d33fe0203c6d7843` |
| standalone-AMD | `data.cpk::model/weapon/wp03E_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `cefcfeb86fb2d268879fea92227a1d251c97248a0105f7172ba4002dc442dc2b` |
| standalone-AMD | `data.cpk::model/weapon/wp03E_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x4450` | 128 | `63a9756d6003fde41d823ae6e22071096c6bf1eff3e3c789336ee1712073354a` |
| standalone-AMD | `data.cpk::model/weapon/wp03E_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `d21f41b39b9b7bf2e42a08bcf595679a67a6a9902a8e45286f08298834ae8c0d` |
| standalone-AMD | `data.cpk::model/weapon/wp03E_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x4450` | 192 | `3742495af0740fd9501d707204a9d629c68dd772e6ef5136eb177ef410d75c41` |
| standalone-AMD | `data.cpk::model/weapon/wp03F_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp03F_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4610` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp03F_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp03F_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4610` | 192 | `36bca59f39e7593f9771ef2c88a5030de2ead679fc56a006d33fe0203c6d7843` |
| standalone-AMD | `data.cpk::model/weapon/wp040_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp040_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4610` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp040_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp040_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4610` | 192 | `36bca59f39e7593f9771ef2c88a5030de2ead679fc56a006d33fe0203c6d7843` |
| standalone-AMD | `data.cpk::model/weapon/wp041_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `cefcfeb86fb2d268879fea92227a1d251c97248a0105f7172ba4002dc442dc2b` |
| standalone-AMD | `data.cpk::model/weapon/wp041_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x4450` | 128 | `63a9756d6003fde41d823ae6e22071096c6bf1eff3e3c789336ee1712073354a` |
| standalone-AMD | `data.cpk::model/weapon/wp041_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `d21f41b39b9b7bf2e42a08bcf595679a67a6a9902a8e45286f08298834ae8c0d` |
| standalone-AMD | `data.cpk::model/weapon/wp041_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x4450` | 192 | `3742495af0740fd9501d707204a9d629c68dd772e6ef5136eb177ef410d75c41` |
| standalone-AMD | `data.cpk::model/weapon/wp042_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp042_L.AMD` | `0x0` / `a162795741cc125da499e79d013ce82d85753fba54b8a68c32fc8ac49d37e8fc` | EFFECT_TRACK /`2E3` | `0x4610` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp042_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4578` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp042_R.AMD` | `0x0` / `8efcb2fb456d24b998bcee900aff95292d421a0fb08e2901847f6df51e16a9ee` | EFFECT_TRACK /`2E3` | `0x4610` | 192 | `36bca59f39e7593f9771ef2c88a5030de2ead679fc56a006d33fe0203c6d7843` |
| standalone-AMD | `data.cpk::model/weapon/wp043_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `cefcfeb86fb2d268879fea92227a1d251c97248a0105f7172ba4002dc442dc2b` |
| standalone-AMD | `data.cpk::model/weapon/wp043_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x4450` | 128 | `63a9756d6003fde41d823ae6e22071096c6bf1eff3e3c789336ee1712073354a` |
| standalone-AMD | `data.cpk::model/weapon/wp043_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `d21f41b39b9b7bf2e42a08bcf595679a67a6a9902a8e45286f08298834ae8c0d` |
| standalone-AMD | `data.cpk::model/weapon/wp043_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x4450` | 192 | `3742495af0740fd9501d707204a9d629c68dd772e6ef5136eb177ef410d75c41` |
| standalone-AMD | `data.cpk::model/weapon/wp044_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `cefcfeb86fb2d268879fea92227a1d251c97248a0105f7172ba4002dc442dc2b` |
| standalone-AMD | `data.cpk::model/weapon/wp044_L.AMD` | `0x0` / `1b98a4494a8558a2552c94c4daf1106bec5145f8ced54b4caf1290b588698fce` | EFFECT_TRACK /`2E3` | `0x4450` | 128 | `63a9756d6003fde41d823ae6e22071096c6bf1eff3e3c789336ee1712073354a` |
| standalone-AMD | `data.cpk::model/weapon/wp044_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x43B8` | 128 | `d21f41b39b9b7bf2e42a08bcf595679a67a6a9902a8e45286f08298834ae8c0d` |
| standalone-AMD | `data.cpk::model/weapon/wp044_R.AMD` | `0x0` / `fd1a645b064c73ede051b8674db10d69ba40e65c0eafbef5f5ca9fe835b6fb54` | EFFECT_TRACK /`2E3` | `0x4450` | 192 | `3742495af0740fd9501d707204a9d629c68dd772e6ef5136eb177ef410d75c41` |
| standalone-AMD | `data.cpk::model/weapon/wp045_L.AMD` | `0x0` / `88468fc298d60cf7e3a865eec8c30945824346ce091d49aa4a26b1b2c9237188` | EFFECT_TRACK /`2E3` | `0x4478` | 128 | `060be45c93e1ba57a110595fd45b9a5e2f627ac36e78357744dad66c862a9224` |
| standalone-AMD | `data.cpk::model/weapon/wp045_L.AMD` | `0x0` / `88468fc298d60cf7e3a865eec8c30945824346ce091d49aa4a26b1b2c9237188` | EFFECT_TRACK /`2E3` | `0x4510` | 128 | `83ec9d874526fb0821ca99431cdd57c1eb8eff44c07e9b06583f738692856438` |
| standalone-AMD | `data.cpk::model/weapon/wp045_R.AMD` | `0x0` / `bb93f4238ebdb0e23ba22c165051c710593614566230ba24d89903a755f9fc7a` | EFFECT_TRACK /`2E3` | `0x4478` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp045_R.AMD` | `0x0` / `bb93f4238ebdb0e23ba22c165051c710593614566230ba24d89903a755f9fc7a` | EFFECT_TRACK /`2E3` | `0x4510` | 192 | `faa80fc1e6695f6c5932d2ab7782aeda90cd7515f936253ec97a1a1a057152bc` |
| standalone-AMD | `data.cpk::model/weapon/wp046_L.AMD` | `0x0` / `6bb0d1ef678d53ce51fe67e41c2a1cb2036b27541afd4ba33ef61c1ea86b7e55` | EFFECT_TRACK /`2E3` | `0x5D18` | 128 | `ae83aa0552494a05fd0f29dc17cbd4839489c8b5e269ba39f269d0eb149096c7` |
| standalone-AMD | `data.cpk::model/weapon/wp046_L.AMD` | `0x0` / `6bb0d1ef678d53ce51fe67e41c2a1cb2036b27541afd4ba33ef61c1ea86b7e55` | EFFECT_TRACK /`2E3` | `0x5DB0` | 128 | `63e3adcd6f175c68842516d73d1d7cc3d80f3c1b84dd2a28face66c57169c9fd` |
| standalone-AMD | `data.cpk::model/weapon/wp046_R.AMD` | `0x0` / `63318b724aa14d64ae88dcd418486de90715e0f941af552dbb395f930a76a4b1` | EFFECT_TRACK /`2E3` | `0x5D18` | 128 | `87daad8a2099a351d24f85db30d27c46fddae46d994fafc322f0f7baee88ebce` |
| standalone-AMD | `data.cpk::model/weapon/wp046_R.AMD` | `0x0` / `63318b724aa14d64ae88dcd418486de90715e0f941af552dbb395f930a76a4b1` | EFFECT_TRACK /`2E3` | `0x5DB0` | 192 | `16c5b1ddcaa32e5007003cbef3b972a5af1ebd2eda0ac892936956e284f1bc91` |
| standalone-AMD | `data.cpk::model/weapon/wp04D.AMD` | `0x0` / `cb784800df983cd0ea82b5d1f625685500cb8206e5e2a813d0e04cf2bb199f30` | EFFECT_TRACK /`2E3` | `0x8818` | 192 | `9cb01954ef3e753f326c94f995e59249dce9afc99979903292847fd2cb723ad2` |
| standalone-AMD | `data.cpk::model/weapon/wp04E.AMD` | `0x0` / `116ac981b2779f8ae3576d284aaba976d126ca219bf12d04ff58dfefbd02f09f` | EFFECT_TRACK /`2E3` | `0x8818` | 192 | `be2a1bb04eb4dc66fc07d7e43b2cd447ff36e779ee0a341de47db3397bcdb263` |
| standalone-AMD | `data.cpk::model/weapon/wp04F.AMD` | `0x0` / `f0373a21340537ee523236626f4df9c016746ed8a34bdbccd480c34c0efdde20` | EFFECT_TRACK /`2E3` | `0x9EB8` | 192 | `bdce0010041868987b79e8d2540e7ee78dc963adaef496bfd170e700125c277d` |
| standalone-AMD | `data.cpk::model/weapon/wp050.AMD` | `0x0` / `f0373a21340537ee523236626f4df9c016746ed8a34bdbccd480c34c0efdde20` | EFFECT_TRACK /`2E3` | `0x9EB8` | 192 | `bdce0010041868987b79e8d2540e7ee78dc963adaef496bfd170e700125c277d` |
| standalone-AMD | `data.cpk::model/weapon/wp051.AMD` | `0x0` / `5a04922b8bc5b086770dcdbee1d053813255c7810c9f66e21743d7e89267b5c9` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `714bfdc492e337fa21ab843188b2d5ae6b05865fbc115f8cd4d1f46a5c0d7c16` |
| standalone-AMD | `data.cpk::model/weapon/wp052.AMD` | `0x0` / `26a00e10362eac8dec1c3805e5b484fefda4bb3e429610a14fabc7d5c7e97594` | EFFECT_TRACK /`2E3` | `0x9D18` | 192 | `7afaf6db321d21a356ce13b3e0530783895f8f3e67313ad7e58a35b39687e93f` |
| standalone-AMD | `data.cpk::model/weapon/wp053.AMD` | `0x0` / `ee7e716ecb8bf4619298d31ccad3b8e6b6f32b4313dc5def3b0a05147c74d6a0` | EFFECT_TRACK /`2E3` | `0x8818` | 192 | `544813d54523a679e7608c851a25f042348ce5154e0547ccce9e9163c603c6d0` |
| standalone-AMD | `data.cpk::model/weapon/wp054.AMD` | `0x0` / `3110b033cb07afa15c87922024aec21b8a8e443579b6235fde808e58913db8f1` | EFFECT_TRACK /`2E3` | `0x8A58` | 192 | `47703afcee4c2c9d15a407b11636f2ac9fbfbf603324511cf06ced483142cf3f` |
| standalone-AMD | `data.cpk::model/weapon/wp055.AMD` | `0x0` / `26a00e10362eac8dec1c3805e5b484fefda4bb3e429610a14fabc7d5c7e97594` | EFFECT_TRACK /`2E3` | `0x9D18` | 192 | `7afaf6db321d21a356ce13b3e0530783895f8f3e67313ad7e58a35b39687e93f` |
| standalone-AMD | `data.cpk::model/weapon/wp056.AMD` | `0x0` / `cada2664ac2d47118509182c3687cec117176c2d764c6f5a9aa3e0c5b5e22d5e` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `f202591d77dc82994f3de8ec2bcc7363f326c5dd031141d92e819ea3b23a00b5` |
| standalone-AMD | `data.cpk::model/weapon/wp057.AMD` | `0x0` / `43db7b617abfdf9331fca8b706c4507e114d37161cc935fab8c207bdb8787e43` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `563ea225a0a3c78802f83f6b4a80cba2989538e05a5ef9240ce54b8eec6e92e1` |
| standalone-AMD | `data.cpk::model/weapon/wp058.AMD` | `0x0` / `b07c1de7bcead65ee1adef05ebb69659791ba422a42b7ebb021f9fb2132970af` | EFFECT_TRACK /`2E3` | `0x8A58` | 192 | `dd87d5d37b95fdd01b297a0a580dcb8dde22450f68dcbc6e63a124b335f8d858` |
| standalone-AMD | `data.cpk::model/weapon/wp059.AMD` | `0x0` / `32516d8f6339501ba538d7aa2b1fa272d98a74eb262e626aa7a19538b56f8ff4` | EFFECT_TRACK /`2E3` | `0x9D18` | 192 | `ce1e4bb1f0d2e4ab0f1d9691efb99f5841f4046ee9801ced561c2394529d17f4` |
| standalone-AMD | `data.cpk::model/weapon/wp05A.AMD` | `0x0` / `9660ed2dbf5b22109fd3252bdf005939cc02acc05f029c7ab9b6b154a9b21ef5` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `7a10dd6b2e06b0a05dec7362914234815473a1b27236a894dc34112528a96905` |
| standalone-AMD | `data.cpk::model/weapon/wp05B.AMD` | `0x0` / `ecebdc656dd4531800db38e4dc83a127e69b588acdfa7f97559c729508503460` | EFFECT_TRACK /`2E3` | `0x8818` | 192 | `8304173af1bf8e3209228cad04a30c361d7b9980cfc38f31b415c9dda2e0090f` |
| standalone-AMD | `data.cpk::model/weapon/wp05C.AMD` | `0x0` / `502c5843ed6be73d9f748941c3080e2755e763f66198c26e4ce20c6fc64f0d48` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `da4db8eb5550e5a057ca0fcfd009ebe1301e2eae9745ab091df776338ff303ec` |
| standalone-AMD | `data.cpk::model/weapon/wp05D.AMD` | `0x0` / `5a04922b8bc5b086770dcdbee1d053813255c7810c9f66e21743d7e89267b5c9` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `714bfdc492e337fa21ab843188b2d5ae6b05865fbc115f8cd4d1f46a5c0d7c16` |
| standalone-AMD | `data.cpk::model/weapon/wp05E.AMD` | `0x0` / `f0373a21340537ee523236626f4df9c016746ed8a34bdbccd480c34c0efdde20` | EFFECT_TRACK /`2E3` | `0x9EB8` | 192 | `bdce0010041868987b79e8d2540e7ee78dc963adaef496bfd170e700125c277d` |
| standalone-AMD | `data.cpk::model/weapon/wp05F.AMD` | `0x0` / `b8de004f8a3e05d4302f1d81de5a02d71b3e10200e0d98357c38854e5e040a57` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `4609463c25c00400c9fdb8c9faf4bb0549d1a49ab611f1f59b0cce116bbeb9a4` |
| standalone-AMD | `data.cpk::model/weapon/wp060.AMD` | `0x0` / `f0373a21340537ee523236626f4df9c016746ed8a34bdbccd480c34c0efdde20` | EFFECT_TRACK /`2E3` | `0x9EB8` | 192 | `bdce0010041868987b79e8d2540e7ee78dc963adaef496bfd170e700125c277d` |
| standalone-AMD | `data.cpk::model/weapon/wp061.AMD` | `0x0` / `897bf866331946a34e00d7b6af4f04ce155e2a6cc737617605f4d20cae4c395e` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `f1d220842fc5ca5868229b32ed1ecf3338113f15a8d6cf0c9a9ecdd480b0ece4` |
| standalone-AMD | `data.cpk::model/weapon/wp062.AMD` | `0x0` / `4ed8aa430dd61bd8533669d8cfac5216480fb7ef4ad1009f2ef5641c6c3f5f4f` | EFFECT_TRACK /`2E3` | `0x9678` | 192 | `f2838151854d5d61fef9c24d679426a72e4709710e1a5d2451c4ad5f1817bfc5` |
| standalone-AMD | `data.cpk::model/weapon/wp063.AMD` | `0x0` / `9c01cc5fcae4a57260920045512b1cf7a53c3e9b58a0b6945203e950df58dee2` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `872986eaa6f3059f5a1d42bd662a24a3ae0a44998a1f9443674a62aa6375bd6d` |
| standalone-AMD | `data.cpk::model/weapon/wp064.AMD` | `0x0` / `78de8ce500de07b5663ded927afa6ea23607e92da85a6ea116f561fe87d54e3c` | EFFECT_TRACK /`2E3` | `0x9678` | 192 | `162bfdadebd6cfe627fe26456bca53b9ad1abf584bb985d2b32f6f39e33f49bf` |
| standalone-AMD | `data.cpk::model/weapon/wp065.AMD` | `0x0` / `78de8ce500de07b5663ded927afa6ea23607e92da85a6ea116f561fe87d54e3c` | EFFECT_TRACK /`2E3` | `0x9678` | 192 | `162bfdadebd6cfe627fe26456bca53b9ad1abf584bb985d2b32f6f39e33f49bf` |
| standalone-AMD | `data.cpk::model/weapon/wp066.AMD` | `0x0` / `dec09e447e0a7082283c02071ca007299288625f235ef86556eaf70083182832` | EFFECT_TRACK /`2E3` | `0x8A58` | 192 | `4f8104ab07248a8f0fa7bf874cdee5b190d916cb68a73127f59986a84f47b5d8` |
| standalone-AMD | `data.cpk::model/weapon/wp067.AMD` | `0x0` / `8c2df42382885b8eb80fa0a2f678241519352533a7da30a1263bccf02f64d757` | EFFECT_TRACK /`2E3` | `0xA018` | 192 | `a46c0bb4369f4ad660dab9e03473e2e8551f8ec42ea2b3becf8d35e42236e9ec` |
| standalone-AMD | `data.cpk::model/weapon/wp068.AMD` | `0x0` / `5975b9b86e5e65b2e950037f43e265670fcfc00cf9bc745db60978a492e48c3c` | EFFECT_TRACK /`2E3` | `0x9F98` | 192 | `137523332e800cd4cbc51686809d3b1a10729a9aec331d221dcde5889d19242b` |
| standalone-AMD | `data.cpk::model/weapon/wp096.AMD` | `0x0` / `d4fa5727d5c622cfc81fa30521e122b07e7e36f6e7b9420aea23396f73939bda` | EFFECT_TRACK /`2E3` | `0x5718` | 128 | `7fe96109b2055c335e1fbcf1d536bb8b1d87f5beb1f3b16f5873a918a22632b2` |
| standalone-AMD | `data.cpk::model/weapon/wp097.AMD` | `0x0` / `068d0fcda454a327a06b8e940af59339c7d4c469e3628af2b39bca040671550e` | EFFECT_TRACK /`2E3` | `0x54D8` | 128 | `7ec54f769a1aaaa5a2c6df8ddc9bee6f76d6ebfd42312571392036f7154dc169` |
| standalone-AMD | `data.cpk::model/weapon/wp098.AMD` | `0x0` / `068d0fcda454a327a06b8e940af59339c7d4c469e3628af2b39bca040671550e` | EFFECT_TRACK /`2E3` | `0x54D8` | 128 | `7ec54f769a1aaaa5a2c6df8ddc9bee6f76d6ebfd42312571392036f7154dc169` |
| standalone-AMD | `data.cpk::model/weapon/wp099.AMD` | `0x0` / `068d0fcda454a327a06b8e940af59339c7d4c469e3628af2b39bca040671550e` | EFFECT_TRACK /`2E3` | `0x54D8` | 128 | `7ec54f769a1aaaa5a2c6df8ddc9bee6f76d6ebfd42312571392036f7154dc169` |
| standalone-AMD | `data.cpk::model/weapon/wp09A.AMD` | `0x0` / `068d0fcda454a327a06b8e940af59339c7d4c469e3628af2b39bca040671550e` | EFFECT_TRACK /`2E3` | `0x54D8` | 128 | `7ec54f769a1aaaa5a2c6df8ddc9bee6f76d6ebfd42312571392036f7154dc169` |
| standalone-AMD | `data.cpk::model/weapon/wp09B.AMD` | `0x0` / `068d0fcda454a327a06b8e940af59339c7d4c469e3628af2b39bca040671550e` | EFFECT_TRACK /`2E3` | `0x54D8` | 128 | `7ec54f769a1aaaa5a2c6df8ddc9bee6f76d6ebfd42312571392036f7154dc169` |
| standalone-AMD | `data.cpk::model/weapon/wp09C.AMD` | `0x0` / `5ffe61233e50b1cd0de33df4edbdd0ad05ad1178b1213d55a40b7e6d0d476da5` | EFFECT_TRACK /`2E3` | `0x5F38` | 128 | `e4491876850b2e0893cdbdfc6dc5b2067e3e5ba38f871bdc07655d8a5cb6fbdf` |
| standalone-AMD | `data.cpk::model/weapon/wp09D.AMD` | `0x0` / `5ffe61233e50b1cd0de33df4edbdd0ad05ad1178b1213d55a40b7e6d0d476da5` | EFFECT_TRACK /`2E3` | `0x5F38` | 128 | `e4491876850b2e0893cdbdfc6dc5b2067e3e5ba38f871bdc07655d8a5cb6fbdf` |
| standalone-AMD | `data.cpk::model/weapon/wp09E.AMD` | `0x0` / `e6d1cab0db87eda428f040131822c6182446f12ea2d25c00c67985986f480283` | EFFECT_TRACK /`2E3` | `0x50F8` | 128 | `89633ffdabf60089685ebf2d6ed2109c7d7971a95782bbc61e53cedb1f358c17` |
| standalone-AMD | `data.cpk::model/weapon/wp09F.AMD` | `0x0` / `c04c6a9cabc8cf611e474fe8197598ed34498e20cb2dbac3dd7a9c30b0dcd45c` | EFFECT_TRACK /`2E3` | `0x3B18` | 128 | `191df17720c8175f58f4f1cc03179d63e4e1548456a83d2a2bf8f53a67c4df5c` |
| standalone-AMD | `data.cpk::model/weapon/wp0A0.AMD` | `0x0` / `5ffe61233e50b1cd0de33df4edbdd0ad05ad1178b1213d55a40b7e6d0d476da5` | EFFECT_TRACK /`2E3` | `0x5F38` | 128 | `e4491876850b2e0893cdbdfc6dc5b2067e3e5ba38f871bdc07655d8a5cb6fbdf` |
| standalone-AMD | `data.cpk::model/weapon/wp0A1.AMD` | `0x0` / `c04c6a9cabc8cf611e474fe8197598ed34498e20cb2dbac3dd7a9c30b0dcd45c` | EFFECT_TRACK /`2E3` | `0x3B18` | 128 | `191df17720c8175f58f4f1cc03179d63e4e1548456a83d2a2bf8f53a67c4df5c` |
| standalone-AMD | `data.cpk::model/weapon/wp0A2.AMD` | `0x0` / `e6d1cab0db87eda428f040131822c6182446f12ea2d25c00c67985986f480283` | EFFECT_TRACK /`2E3` | `0x50F8` | 128 | `89633ffdabf60089685ebf2d6ed2109c7d7971a95782bbc61e53cedb1f358c17` |
| standalone-AMD | `data.cpk::model/weapon/wp0A3.AMD` | `0x0` / `c04c6a9cabc8cf611e474fe8197598ed34498e20cb2dbac3dd7a9c30b0dcd45c` | EFFECT_TRACK /`2E3` | `0x3B18` | 128 | `191df17720c8175f58f4f1cc03179d63e4e1548456a83d2a2bf8f53a67c4df5c` |
| standalone-AMD | `data.cpk::model/weapon/wp0A4.AMD` | `0x0` / `c04c6a9cabc8cf611e474fe8197598ed34498e20cb2dbac3dd7a9c30b0dcd45c` | EFFECT_TRACK /`2E3` | `0x3B18` | 128 | `191df17720c8175f58f4f1cc03179d63e4e1548456a83d2a2bf8f53a67c4df5c` |
| standalone-AMD | `data.cpk::model/weapon/wp0A5.AMD` | `0x0` / `e6d1cab0db87eda428f040131822c6182446f12ea2d25c00c67985986f480283` | EFFECT_TRACK /`2E3` | `0x50F8` | 128 | `89633ffdabf60089685ebf2d6ed2109c7d7971a95782bbc61e53cedb1f358c17` |
| standalone-AMD | `data.cpk::model/weapon/wp0A6.AMD` | `0x0` / `e6d1cab0db87eda428f040131822c6182446f12ea2d25c00c67985986f480283` | EFFECT_TRACK /`2E3` | `0x50F8` | 128 | `89633ffdabf60089685ebf2d6ed2109c7d7971a95782bbc61e53cedb1f358c17` |
| standalone-AMD | `data.cpk::model/weapon/wp0A7.AMD` | `0x0` / `5ffe61233e50b1cd0de33df4edbdd0ad05ad1178b1213d55a40b7e6d0d476da5` | EFFECT_TRACK /`2E3` | `0x5F38` | 128 | `e4491876850b2e0893cdbdfc6dc5b2067e3e5ba38f871bdc07655d8a5cb6fbdf` |
| standalone-AMD | `data.cpk::model/weapon/wp0A8.AMD` | `0x0` / `5ffe61233e50b1cd0de33df4edbdd0ad05ad1178b1213d55a40b7e6d0d476da5` | EFFECT_TRACK /`2E3` | `0x5F38` | 128 | `e4491876850b2e0893cdbdfc6dc5b2067e3e5ba38f871bdc07655d8a5cb6fbdf` |
| standalone-AMD | `data.cpk::model/weapon/wp0A9.AMD` | `0x0` / `e6d1cab0db87eda428f040131822c6182446f12ea2d25c00c67985986f480283` | EFFECT_TRACK /`2E3` | `0x50F8` | 128 | `89633ffdabf60089685ebf2d6ed2109c7d7971a95782bbc61e53cedb1f358c17` |
| standalone-AMD | `data.cpk::model/weapon/wp0AA.AMD` | `0x0` / `e6d1cab0db87eda428f040131822c6182446f12ea2d25c00c67985986f480283` | EFFECT_TRACK /`2E3` | `0x50F8` | 128 | `89633ffdabf60089685ebf2d6ed2109c7d7971a95782bbc61e53cedb1f358c17` |
| standalone-AMD | `data.cpk::model/weapon/wp0AB.AMD` | `0x0` / `e6d1cab0db87eda428f040131822c6182446f12ea2d25c00c67985986f480283` | EFFECT_TRACK /`2E3` | `0x50F8` | 128 | `89633ffdabf60089685ebf2d6ed2109c7d7971a95782bbc61e53cedb1f358c17` |
| standalone-AMD | `data.cpk::model/weapon/wp0AC.AMD` | `0x0` / `e6d1cab0db87eda428f040131822c6182446f12ea2d25c00c67985986f480283` | EFFECT_TRACK /`2E3` | `0x50F8` | 128 | `89633ffdabf60089685ebf2d6ed2109c7d7971a95782bbc61e53cedb1f358c17` |
| standalone-AMD | `data.cpk::model/weapon/wp0AD.AMD` | `0x0` / `82248edea75924200704cc333788e72c1de4095c6a8b892cfea13496ba10e841` | EFFECT_TRACK /`2E3` | `0x53F8` | 128 | `bc1390fae8b7ba79f2f4e495edd0fb4d4bc2454e54ea66cb56e09a7eefd842f9` |
| standalone-AMD | `data.cpk::model/weapon/wp0AE.AMD` | `0x0` / `5ffe61233e50b1cd0de33df4edbdd0ad05ad1178b1213d55a40b7e6d0d476da5` | EFFECT_TRACK /`2E3` | `0x5F38` | 128 | `e4491876850b2e0893cdbdfc6dc5b2067e3e5ba38f871bdc07655d8a5cb6fbdf` |
| standalone-AMD | `data.cpk::model/weapon/wp0AF.AMD` | `0x0` / `f111619900089af7ca64ae5e04a7d950897628f7af768a3902fdf92f60444e11` | EFFECT_TRACK /`2E3` | `0x4758` | 128 | `454e9b8e62d53dc2c84770a08b62d75f7055645338bb5edfb4ea1953afbc57fb` |
| standalone-AMD | `data.cpk::model/weapon/wp0D9.AMD` | `0x0` / `329279652a08c3e517868f93a5a4314f8dc19ea52f3c6d7da5057778b1d0992a` | EFFECT_TRACK /`2E3` | `0x5738` | 128 | `a9752c4919196b41b29d8b0205607d0a74a2fe3a7869147747e263ca6a1f4e71` |
| standalone-AMD | `data.cpk::model/weapon/wp0D9.AMD` | `0x0` / `329279652a08c3e517868f93a5a4314f8dc19ea52f3c6d7da5057778b1d0992a` | EFFECT_TRACK /`2E3` | `0x57D0` | 256 | `c909a51d2db66e1ec0c961b6a12c4f979188b6b00bc2de006cedcc1039417402` |
| standalone-AMD | `data.cpk::model/weapon/wp0DA.AMD` | `0x0` / `1a567e76769c0669586da5518506bbec9b468269d907f49830662862e1509a5a` | EFFECT_TRACK /`2E3` | `0x51D8` | 256 | `45277478282fc1ed22645851924e8dd8bba69f41f36a9dcfce7dd6b690306fd4` |
| standalone-AMD | `data.cpk::model/weapon/wp0DA.AMD` | `0x0` / `1a567e76769c0669586da5518506bbec9b468269d907f49830662862e1509a5a` | EFFECT_TRACK /`2E3` | `0x52F0` | 672 | `255568f2c161bf381013136782dbb87145e07701697166522e62ba3d9614bb85` |
| standalone-AMD | `data.cpk::model/weapon/wp0DB.AMD` | `0x0` / `a176653980b5603cb584d9092c3acf9f488f40fd073bddf64ec37a41844c3b0e` | EFFECT_TRACK /`2E3` | `0x5058` | 256 | `c08ece06db17f19bb3091af912982db0d0a2f2a9a605ec6e51418b37625ed899` |
| standalone-AMD | `data.cpk::model/weapon/wp0DB.AMD` | `0x0` / `a176653980b5603cb584d9092c3acf9f488f40fd073bddf64ec37a41844c3b0e` | EFFECT_TRACK /`2E3` | `0x5170` | 672 | `167ffb5d91e96f04dbf78e66e7e22a1196af8884a660f8199c26f71b8d942415` |
| standalone-AMD | `data.cpk::model/weapon/wp0DC.AMD` | `0x0` / `a176653980b5603cb584d9092c3acf9f488f40fd073bddf64ec37a41844c3b0e` | EFFECT_TRACK /`2E3` | `0x5058` | 256 | `c08ece06db17f19bb3091af912982db0d0a2f2a9a605ec6e51418b37625ed899` |
| standalone-AMD | `data.cpk::model/weapon/wp0DC.AMD` | `0x0` / `a176653980b5603cb584d9092c3acf9f488f40fd073bddf64ec37a41844c3b0e` | EFFECT_TRACK /`2E3` | `0x5170` | 672 | `167ffb5d91e96f04dbf78e66e7e22a1196af8884a660f8199c26f71b8d942415` |
| standalone-AMD | `data.cpk::model/weapon/wp0DD.AMD` | `0x0` / `329279652a08c3e517868f93a5a4314f8dc19ea52f3c6d7da5057778b1d0992a` | EFFECT_TRACK /`2E3` | `0x5738` | 128 | `a9752c4919196b41b29d8b0205607d0a74a2fe3a7869147747e263ca6a1f4e71` |
| standalone-AMD | `data.cpk::model/weapon/wp0DD.AMD` | `0x0` / `329279652a08c3e517868f93a5a4314f8dc19ea52f3c6d7da5057778b1d0992a` | EFFECT_TRACK /`2E3` | `0x57D0` | 256 | `c909a51d2db66e1ec0c961b6a12c4f979188b6b00bc2de006cedcc1039417402` |
| standalone-AMD | `data.cpk::model/weapon/wp0DE.AMD` | `0x0` / `329279652a08c3e517868f93a5a4314f8dc19ea52f3c6d7da5057778b1d0992a` | EFFECT_TRACK /`2E3` | `0x5738` | 128 | `a9752c4919196b41b29d8b0205607d0a74a2fe3a7869147747e263ca6a1f4e71` |
| standalone-AMD | `data.cpk::model/weapon/wp0DE.AMD` | `0x0` / `329279652a08c3e517868f93a5a4314f8dc19ea52f3c6d7da5057778b1d0992a` | EFFECT_TRACK /`2E3` | `0x57D0` | 256 | `c909a51d2db66e1ec0c961b6a12c4f979188b6b00bc2de006cedcc1039417402` |
| standalone-AMD | `data.cpk::model/weapon/wp0DF.AMD` | `0x0` / `329279652a08c3e517868f93a5a4314f8dc19ea52f3c6d7da5057778b1d0992a` | EFFECT_TRACK /`2E3` | `0x5738` | 128 | `a9752c4919196b41b29d8b0205607d0a74a2fe3a7869147747e263ca6a1f4e71` |
| standalone-AMD | `data.cpk::model/weapon/wp0DF.AMD` | `0x0` / `329279652a08c3e517868f93a5a4314f8dc19ea52f3c6d7da5057778b1d0992a` | EFFECT_TRACK /`2E3` | `0x57D0` | 256 | `c909a51d2db66e1ec0c961b6a12c4f979188b6b00bc2de006cedcc1039417402` |
| standalone-AMD | `data.cpk::model/weapon/wp0E0.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5678` | 256 | `7cccdb05e5b172f27571b4512bcf5df0aa4bb181c0ab50d96ce86f6bdafeaecc` |
| standalone-AMD | `data.cpk::model/weapon/wp0E0.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5790` | 672 | `a834fca1327abb22f77d25f829d797586b75584555ec86d53925dea4feac7ac4` |
| standalone-AMD | `data.cpk::model/weapon/wp0E1.AMD` | `0x0` / `2c9f02a9b5992293273dd3d1ec7060917f1c1adc183a427e4571486bf996337a` | EFFECT_TRACK /`2E3` | `0x5738` | 128 | `5f080a2c78f8d7ac07a8055952a43c7cac24c9c4e48bc38dff7e6904f7ebc02b` |
| standalone-AMD | `data.cpk::model/weapon/wp0E1.AMD` | `0x0` / `2c9f02a9b5992293273dd3d1ec7060917f1c1adc183a427e4571486bf996337a` | EFFECT_TRACK /`2E3` | `0x57D0` | 256 | `8749068f495c5e23ed4e02a3e04e80cae77e02a79b9b8bd7651a2a5ae60c13e2` |
| standalone-AMD | `data.cpk::model/weapon/wp0E2.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5678` | 256 | `7cccdb05e5b172f27571b4512bcf5df0aa4bb181c0ab50d96ce86f6bdafeaecc` |
| standalone-AMD | `data.cpk::model/weapon/wp0E2.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5790` | 672 | `a834fca1327abb22f77d25f829d797586b75584555ec86d53925dea4feac7ac4` |
| standalone-AMD | `data.cpk::model/weapon/wp0E3.AMD` | `0x0` / `a176653980b5603cb584d9092c3acf9f488f40fd073bddf64ec37a41844c3b0e` | EFFECT_TRACK /`2E3` | `0x5058` | 256 | `c08ece06db17f19bb3091af912982db0d0a2f2a9a605ec6e51418b37625ed899` |
| standalone-AMD | `data.cpk::model/weapon/wp0E3.AMD` | `0x0` / `a176653980b5603cb584d9092c3acf9f488f40fd073bddf64ec37a41844c3b0e` | EFFECT_TRACK /`2E3` | `0x5170` | 672 | `167ffb5d91e96f04dbf78e66e7e22a1196af8884a660f8199c26f71b8d942415` |
| standalone-AMD | `data.cpk::model/weapon/wp0E4.AMD` | `0x0` / `bde237eaceac53b22d12f4b77ff20d85276075c23007255a55ef538dad640e52` | EFFECT_TRACK /`2E3` | `0x56B8` | 256 | `0a04b5c64f0450b167ab80cbec55eefb97be308d958676786a8583b6a4917b01` |
| standalone-AMD | `data.cpk::model/weapon/wp0E4.AMD` | `0x0` / `bde237eaceac53b22d12f4b77ff20d85276075c23007255a55ef538dad640e52` | EFFECT_TRACK /`2E3` | `0x57D0` | 672 | `44085ea8917249b5c32087edc395ddfddecd4585a75aa1a3f62b049fcf4de201` |
| standalone-AMD | `data.cpk::model/weapon/wp0E5.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5678` | 256 | `7cccdb05e5b172f27571b4512bcf5df0aa4bb181c0ab50d96ce86f6bdafeaecc` |
| standalone-AMD | `data.cpk::model/weapon/wp0E5.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5790` | 672 | `a834fca1327abb22f77d25f829d797586b75584555ec86d53925dea4feac7ac4` |
| standalone-AMD | `data.cpk::model/weapon/wp0E6.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5678` | 256 | `7cccdb05e5b172f27571b4512bcf5df0aa4bb181c0ab50d96ce86f6bdafeaecc` |
| standalone-AMD | `data.cpk::model/weapon/wp0E6.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5790` | 672 | `a834fca1327abb22f77d25f829d797586b75584555ec86d53925dea4feac7ac4` |
| standalone-AMD | `data.cpk::model/weapon/wp0E7.AMD` | `0x0` / `bde237eaceac53b22d12f4b77ff20d85276075c23007255a55ef538dad640e52` | EFFECT_TRACK /`2E3` | `0x56B8` | 256 | `0a04b5c64f0450b167ab80cbec55eefb97be308d958676786a8583b6a4917b01` |
| standalone-AMD | `data.cpk::model/weapon/wp0E7.AMD` | `0x0` / `bde237eaceac53b22d12f4b77ff20d85276075c23007255a55ef538dad640e52` | EFFECT_TRACK /`2E3` | `0x57D0` | 672 | `44085ea8917249b5c32087edc395ddfddecd4585a75aa1a3f62b049fcf4de201` |
| standalone-AMD | `data.cpk::model/weapon/wp0E8.AMD` | `0x0` / `2c9f02a9b5992293273dd3d1ec7060917f1c1adc183a427e4571486bf996337a` | EFFECT_TRACK /`2E3` | `0x5738` | 128 | `5f080a2c78f8d7ac07a8055952a43c7cac24c9c4e48bc38dff7e6904f7ebc02b` |
| standalone-AMD | `data.cpk::model/weapon/wp0E8.AMD` | `0x0` / `2c9f02a9b5992293273dd3d1ec7060917f1c1adc183a427e4571486bf996337a` | EFFECT_TRACK /`2E3` | `0x57D0` | 256 | `8749068f495c5e23ed4e02a3e04e80cae77e02a79b9b8bd7651a2a5ae60c13e2` |
| standalone-AMD | `data.cpk::model/weapon/wp0E9.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5678` | 256 | `7cccdb05e5b172f27571b4512bcf5df0aa4bb181c0ab50d96ce86f6bdafeaecc` |
| standalone-AMD | `data.cpk::model/weapon/wp0E9.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5790` | 672 | `a834fca1327abb22f77d25f829d797586b75584555ec86d53925dea4feac7ac4` |
| standalone-AMD | `data.cpk::model/weapon/wp0EA.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5678` | 256 | `7cccdb05e5b172f27571b4512bcf5df0aa4bb181c0ab50d96ce86f6bdafeaecc` |
| standalone-AMD | `data.cpk::model/weapon/wp0EA.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5790` | 672 | `a834fca1327abb22f77d25f829d797586b75584555ec86d53925dea4feac7ac4` |
| standalone-AMD | `data.cpk::model/weapon/wp0EB.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5678` | 256 | `7cccdb05e5b172f27571b4512bcf5df0aa4bb181c0ab50d96ce86f6bdafeaecc` |
| standalone-AMD | `data.cpk::model/weapon/wp0EB.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5790` | 672 | `a834fca1327abb22f77d25f829d797586b75584555ec86d53925dea4feac7ac4` |
| standalone-AMD | `data.cpk::model/weapon/wp0EC.AMD` | `0x0` / `bde237eaceac53b22d12f4b77ff20d85276075c23007255a55ef538dad640e52` | EFFECT_TRACK /`2E3` | `0x56B8` | 256 | `0a04b5c64f0450b167ab80cbec55eefb97be308d958676786a8583b6a4917b01` |
| standalone-AMD | `data.cpk::model/weapon/wp0EC.AMD` | `0x0` / `bde237eaceac53b22d12f4b77ff20d85276075c23007255a55ef538dad640e52` | EFFECT_TRACK /`2E3` | `0x57D0` | 672 | `44085ea8917249b5c32087edc395ddfddecd4585a75aa1a3f62b049fcf4de201` |
| standalone-AMD | `data.cpk::model/weapon/wp0ED.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5678` | 256 | `7cccdb05e5b172f27571b4512bcf5df0aa4bb181c0ab50d96ce86f6bdafeaecc` |
| standalone-AMD | `data.cpk::model/weapon/wp0ED.AMD` | `0x0` / `99538af0ea85dc2faac16b3d0af89826087a88d253cf21b02fe6996cac3d6eb5` | EFFECT_TRACK /`2E3` | `0x5790` | 672 | `a834fca1327abb22f77d25f829d797586b75584555ec86d53925dea4feac7ac4` |
| standalone-AMD | `data.cpk::model/weapon/wp0EE.AMD` | `0x0` / `a8510928cc78266cfd902f9e845ce45ebac6848d4346918ea58604c9352249e3` | EFFECT_TRACK /`2E3` | `0x41F8` | 128 | `84f4ba6312f4e41cbe2ce232b982d9b970a92d3c5d6f7a2d1e4d7a3f5a979514` |
| standalone-AMD | `data.cpk::model/weapon/wp0EE.AMD` | `0x0` / `a8510928cc78266cfd902f9e845ce45ebac6848d4346918ea58604c9352249e3` | EFFECT_TRACK /`2E3` | `0x4290` | 256 | `613f189ad40bed3e7e4918fe781cb317086b9fb7bd6f5aa675a69c20f9e834a7` |
| standalone-AMD | `data.cpk::model/weapon/wp0EF.AMD` | `0x0` / `62c9503078406eae16d8de3a2ae93a3d2cfcee36546055fe1543dbb163ccbbea` | EFFECT_TRACK /`2E3` | `0x8C38` | 256 | `83caf79092d7e611643cfd02eecb5a7564528cafc202b3d40c19207f8c382947` |
| standalone-AMD | `data.cpk::model/weapon/wp0EF.AMD` | `0x0` / `62c9503078406eae16d8de3a2ae93a3d2cfcee36546055fe1543dbb163ccbbea` | EFFECT_TRACK /`2E3` | `0x8D50` | 672 | `9f80ac1e8e3b91e1b80decf1a6828ff763450319efe32fcaf97915b5a6da9069` |
| standalone-AMD | `data.cpk::model/weapon/wp901.AMD` | `0x0` / `a07f3b1bed0e293a227e302f2758364f1771ef56d42225ad00be776825e0ece6` | EFFECT_TRACK /`2E3` | `0x5418` | 128 | `1f6f2b36b989c5ce23b4bcdfef276ce735f2ba517238091309359bc26d18a08e` |
| standalone-AMD | `data.cpk::model/weapon/wp901.AMD` | `0x0` / `a07f3b1bed0e293a227e302f2758364f1771ef56d42225ad00be776825e0ece6` | EFFECT_TRACK /`2E3` | `0x54B0` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp902.AMD` | `0x0` / `a7b86e91748997d80603486d15531e2969f2f96c4c3cb41e760d82c8bfe72e93` | EFFECT_TRACK /`2E3` | `0x43F8` | 128 | `2848876ba656290287266f4b8246fadaa1d29377496b1b6e642c3cf66e05ae79` |
| standalone-AMD | `data.cpk::model/weapon/wp902.AMD` | `0x0` / `a7b86e91748997d80603486d15531e2969f2f96c4c3cb41e760d82c8bfe72e93` | EFFECT_TRACK /`2E3` | `0x4490` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp903.AMD` | `0x0` / `259c45ecbf5e5726c3c0251005977347cd2fd5cb03d00d10396be280f0220ed4` | EFFECT_TRACK /`2E3` | `0x4DB8` | 128 | `f0890634384ddb604c91c4c694502fa547aca786dd41568f811b9900e4e9a4b7` |
| standalone-AMD | `data.cpk::model/weapon/wp903.AMD` | `0x0` / `259c45ecbf5e5726c3c0251005977347cd2fd5cb03d00d10396be280f0220ed4` | EFFECT_TRACK /`2E3` | `0x4E50` | 256 | `36c9a0b98915fb3c6e9f483bff05c612d02fd545bb93001a5b78473c907db472` |
| standalone-AMD | `data.cpk::model/weapon/wp904.AMD` | `0x0` / `d02b95d2188574a3aca5b7c77892792c831c221a9a7750245cf749f8c14b06b3` | EFFECT_TRACK /`2E3` | `0x5458` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp904.AMD` | `0x0` / `d02b95d2188574a3aca5b7c77892792c831c221a9a7750245cf749f8c14b06b3` | EFFECT_TRACK /`2E3` | `0x54F0` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp905.AMD` | `0x0` / `16c156b8f5abb9e2b08de4d9ba4d3ba9abd18187f784a546a1b27c7fcf682ca4` | EFFECT_TRACK /`2E3` | `0x4D58` | 128 | `e01270d9eec0a4f93a47e9cefc72e0bfc95dcc9cd8b49af6d603a0ea1d117310` |
| standalone-AMD | `data.cpk::model/weapon/wp905.AMD` | `0x0` / `16c156b8f5abb9e2b08de4d9ba4d3ba9abd18187f784a546a1b27c7fcf682ca4` | EFFECT_TRACK /`2E3` | `0x4DF0` | 256 | `b3454efc9677a1ac85a0a577f1d59b68da6593e32ecafc9c9a4ae94aca855069` |
| standalone-AMD | `data.cpk::model/weapon/wp906.AMD` | `0x0` / `6d71c9efec84a0f3830ac877046018d99b65d409af52307ec8d72974f36ed832` | EFFECT_TRACK /`2E3` | `0x45D8` | 128 | `0550416b78c91903949869fccdd799fd8f61e4c8574716254e8531eb6584f24c` |
| standalone-AMD | `data.cpk::model/weapon/wp906.AMD` | `0x0` / `6d71c9efec84a0f3830ac877046018d99b65d409af52307ec8d72974f36ed832` | EFFECT_TRACK /`2E3` | `0x4670` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp907.AMD` | `0x0` / `af92cc72d457f8741c850761fbd60a8bfc467feab4d392d248b3f2f6de00a14f` | EFFECT_TRACK /`2E3` | `0x4E58` | 128 | `06fa9de88567698f608256d7913a130637fa77758d5bea8670e4b7ae9c695453` |
| standalone-AMD | `data.cpk::model/weapon/wp907.AMD` | `0x0` / `af92cc72d457f8741c850761fbd60a8bfc467feab4d392d248b3f2f6de00a14f` | EFFECT_TRACK /`2E3` | `0x4EF0` | 256 | `ea718244ccd5b75e572a6a2a9278a69d2600a36a8d009fb86f474fd553114813` |
| standalone-AMD | `data.cpk::model/weapon/wp908.AMD` | `0x0` / `4ac95a873b2eda66e8843f97a38405a7fce313225bb27d839a657c60e9009701` | EFFECT_TRACK /`2E3` | `0x46B8` | 128 | `9d91d9c1da3b79d1a5a5a0c6b6625b7451e79dc4bb9d287d989315d40303b94e` |
| standalone-AMD | `data.cpk::model/weapon/wp908.AMD` | `0x0` / `4ac95a873b2eda66e8843f97a38405a7fce313225bb27d839a657c60e9009701` | EFFECT_TRACK /`2E3` | `0x4750` | 256 | `345ee0018efbbac90d0a64a280ffbe6585494f73c9886a4cadbd3f64edb43989` |
| standalone-AMD | `data.cpk::model/weapon/wp909.AMD` | `0x0` / `811bc396b07fb9d25eb89c0603ad491975250c8adb6f15997c19d80c2b6f4b71` | EFFECT_TRACK /`2E3` | `0x5E58` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp909.AMD` | `0x0` / `811bc396b07fb9d25eb89c0603ad491975250c8adb6f15997c19d80c2b6f4b71` | EFFECT_TRACK /`2E3` | `0x5EF0` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp90A.AMD` | `0x0` / `b35c3026f1b4d3015e488d5267abc684466fd541a8254b1756efae9044f03a53` | EFFECT_TRACK /`2E3` | `0x48D8` | 128 | `66c52cd6b26242e624f59b82b6314a0c583aea60a0def5712689f1f85c1145f1` |
| standalone-AMD | `data.cpk::model/weapon/wp90A.AMD` | `0x0` / `b35c3026f1b4d3015e488d5267abc684466fd541a8254b1756efae9044f03a53` | EFFECT_TRACK /`2E3` | `0x4970` | 256 | `c46f1108bbe2e438c913157222c8df3eb0ce1af28594213c25d75a89093fd169` |
| standalone-AMD | `data.cpk::model/weapon/wp90B.AMD` | `0x0` / `1c76379fb84ce1d994adcf7ed74e08c471f6fef7dab95198c7fa0cba9a10dea8` | EFFECT_TRACK /`2E3` | `0x3F58` | 128 | `69b83d55886463e5c7b450d9986b028027f60d923aa16e26805c16d06f7164bc` |
| standalone-AMD | `data.cpk::model/weapon/wp90B.AMD` | `0x0` / `1c76379fb84ce1d994adcf7ed74e08c471f6fef7dab95198c7fa0cba9a10dea8` | EFFECT_TRACK /`2E3` | `0x3FF0` | 256 | `eac5dcaf91e0cfa2ed1ffa19ace3465fc3ae32c1073bfa018edcb0df5c39f072` |
| standalone-AMD | `data.cpk::model/weapon/wp916_L.AMD` | `0x0` / `2c72062237e8dab9c7ffb34ab9e036b7cf760c8258ca63f7449b3b2023def63a` | EFFECT_TRACK /`2E3` | `0x4058` | 128 | `042736469903329a580a36d27fb42ed1dbc7c5d3a48ac04a9d86b47aca1fec28` |
| standalone-AMD | `data.cpk::model/weapon/wp916_L.AMD` | `0x0` / `2c72062237e8dab9c7ffb34ab9e036b7cf760c8258ca63f7449b3b2023def63a` | EFFECT_TRACK /`2E3` | `0x40F0` | 128 | `73a93148f079d73c5360ef09297182183ff0b1f8820cf3f805dd8c4be8420993` |
| standalone-AMD | `data.cpk::model/weapon/wp916_R.AMD` | `0x0` / `a0b88324a0dde021598cf13c313952fd11866fdcf4a136f6711fa8dc01f5eebf` | EFFECT_TRACK /`2E3` | `0x4058` | 128 | `042736469903329a580a36d27fb42ed1dbc7c5d3a48ac04a9d86b47aca1fec28` |
| standalone-AMD | `data.cpk::model/weapon/wp916_R.AMD` | `0x0` / `a0b88324a0dde021598cf13c313952fd11866fdcf4a136f6711fa8dc01f5eebf` | EFFECT_TRACK /`2E3` | `0x40F0` | 192 | `a54fc5679ab3ca5a9f39090a842c3d800890883df9571976b5dc4368db773fdb` |
| standalone-AMD | `data.cpk::model/weapon/wp917_L.AMD` | `0x0` / `b0c2b2005f5aad74b7bdde585072ea4c0281e172ef486951850fec4197967cf5` | EFFECT_TRACK /`2E3` | `0x4E38` | 128 | `015767c3acb926f31bafbcf1a34f3432969bfc0d434f398a5c9275ca2058023e` |
| standalone-AMD | `data.cpk::model/weapon/wp917_L.AMD` | `0x0` / `b0c2b2005f5aad74b7bdde585072ea4c0281e172ef486951850fec4197967cf5` | EFFECT_TRACK /`2E3` | `0x4ED0` | 128 | `478208f685a1604b5b59692054e1ae24726e5681a4ee6a0aa926dc4b60b390fd` |
| standalone-AMD | `data.cpk::model/weapon/wp917_R.AMD` | `0x0` / `30dc621558f225f3fe8c2409096e3cbe859c8f1c798cd9500ad018e79ecc2ad3` | EFFECT_TRACK /`2E3` | `0x4E38` | 128 | `0ac307b919d635de1653622ff6011c387c2d247f0180805c08afd5c0baad73c9` |
| standalone-AMD | `data.cpk::model/weapon/wp917_R.AMD` | `0x0` / `30dc621558f225f3fe8c2409096e3cbe859c8f1c798cd9500ad018e79ecc2ad3` | EFFECT_TRACK /`2E3` | `0x4ED0` | 192 | `5c97f996656196d14f6fceca615e200ac38e7b65d5a193004d84584bf9cfe696` |
| standalone-AMD | `data.cpk::model/weapon/wp918_L.AMD` | `0x0` / `d52f5cee2044260c49d7f10109733e0449d399c90d80d1bd12dabdc1748b7798` | EFFECT_TRACK /`2E3` | `0x4918` | 128 | `d66f3aa39a7c45842b711b3eb03a038865b9b874ea933e1538878e7ccdcfbd16` |
| standalone-AMD | `data.cpk::model/weapon/wp918_L.AMD` | `0x0` / `d52f5cee2044260c49d7f10109733e0449d399c90d80d1bd12dabdc1748b7798` | EFFECT_TRACK /`2E3` | `0x49B0` | 128 | `fa7f895fb0de7a2adccae26a68848cb0168156589e98309a204fc6bf6feea181` |
| standalone-AMD | `data.cpk::model/weapon/wp918_R.AMD` | `0x0` / `cbde5e6f60cf8b50a03d5f3e5916266966e3c7e5c2083fde98e96d66e9088c0b` | EFFECT_TRACK /`2E3` | `0x4918` | 128 | `b1b21aada555c70a5a9679879cad3031b05713681500073a8c6c7f323e488bff` |
| standalone-AMD | `data.cpk::model/weapon/wp918_R.AMD` | `0x0` / `cbde5e6f60cf8b50a03d5f3e5916266966e3c7e5c2083fde98e96d66e9088c0b` | EFFECT_TRACK /`2E3` | `0x49B0` | 192 | `14e1f376872646a8f2c33fd026e5e95ba58b390b26c1f374e54b6b15042971c2` |
| standalone-AMD | `data.cpk::model/weapon/wp919_L.AMD` | `0x0` / `cc1d12cbccea9c32e6a0e78233716c03fea8e69da097701054c43a8427bfc7d6` | EFFECT_TRACK /`2E3` | `0x3CB8` | 128 | `dabfe452ecc25e1ea25bcf79bf2ef43348c8d3bf493950a366c26b47980a9fe6` |
| standalone-AMD | `data.cpk::model/weapon/wp919_L.AMD` | `0x0` / `cc1d12cbccea9c32e6a0e78233716c03fea8e69da097701054c43a8427bfc7d6` | EFFECT_TRACK /`2E3` | `0x3D50` | 128 | `73a93148f079d73c5360ef09297182183ff0b1f8820cf3f805dd8c4be8420993` |
| standalone-AMD | `data.cpk::model/weapon/wp919_R.AMD` | `0x0` / `e66b983d33c38a6167eb6ceb635e01c3d1900496618d8253c850e9798befd225` | EFFECT_TRACK /`2E3` | `0x3CB8` | 128 | `e1d2c39c0fb118b717ed44977a6f8a1634793870057dc55064ef971c4d2fc615` |
| standalone-AMD | `data.cpk::model/weapon/wp919_R.AMD` | `0x0` / `e66b983d33c38a6167eb6ceb635e01c3d1900496618d8253c850e9798befd225` | EFFECT_TRACK /`2E3` | `0x3D50` | 192 | `a54fc5679ab3ca5a9f39090a842c3d800890883df9571976b5dc4368db773fdb` |
| standalone-AMD | `data.cpk::model/weapon/wp91A_L.AMD` | `0x0` / `3a911f20eb780cb894bd694b134013049c830b8ebc50cecdef6c3983523e2d70` | EFFECT_TRACK /`2E3` | `0x3938` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp91A_L.AMD` | `0x0` / `3a911f20eb780cb894bd694b134013049c830b8ebc50cecdef6c3983523e2d70` | EFFECT_TRACK /`2E3` | `0x39D0` | 128 | `a2a7f05fd34312b68e98b09787953a6ed8118d68926391d58244a82923fd9a87` |
| standalone-AMD | `data.cpk::model/weapon/wp91A_R.AMD` | `0x0` / `bf40269f3b9447d24268fefdd3f3701ae73df1cabf81da1710e5103b521b62f1` | EFFECT_TRACK /`2E3` | `0x3DB8` | 128 | `a138d7a0e4a91449d2e29eeb694ea802203dcaa32fb74c76a2b889e09e56206c` |
| standalone-AMD | `data.cpk::model/weapon/wp91A_R.AMD` | `0x0` / `bf40269f3b9447d24268fefdd3f3701ae73df1cabf81da1710e5103b521b62f1` | EFFECT_TRACK /`2E3` | `0x3E50` | 192 | `3611e96f04954c1565fe43334390aaf4592922d3b0726a42793668f66b4bd129` |
| standalone-AMD | `data.cpk::model/weapon/wp91B_L.AMD` | `0x0` / `cbe32c22169ac296d39790548699a22e635e9ac7a24f30cbce214280386a1724` | EFFECT_TRACK /`2E3` | `0x45F8` | 128 | `bfb137dc3fe1a53a42e62721369a6366f61d7a94f4770e473a578380141175b2` |
| standalone-AMD | `data.cpk::model/weapon/wp91B_L.AMD` | `0x0` / `cbe32c22169ac296d39790548699a22e635e9ac7a24f30cbce214280386a1724` | EFFECT_TRACK /`2E3` | `0x4690` | 128 | `639836aa7a8e010a202e1a87457c889b091113333e42279245f1b52b7aa021df` |
| standalone-AMD | `data.cpk::model/weapon/wp91B_R.AMD` | `0x0` / `53a51d9ae684a4bad359bbe8fa0fe543d51acdbb053a1b81aa4929dd26de0e3c` | EFFECT_TRACK /`2E3` | `0x45F8` | 128 | `464b9c099380d5aa01a075d5bb83f53074dcb47a7fb93d8eaa1400da7ddf16a4` |
| standalone-AMD | `data.cpk::model/weapon/wp91B_R.AMD` | `0x0` / `53a51d9ae684a4bad359bbe8fa0fe543d51acdbb053a1b81aa4929dd26de0e3c` | EFFECT_TRACK /`2E3` | `0x4690` | 192 | `c6d3a23c5fcaf47cd7b6791a9f0db3bac85527b96cd93c4b5fd41c67f62b2e8d` |
| standalone-AMD | `data.cpk::model/weapon/wp91C_L.AMD` | `0x0` / `6c93aecc4ac47e34e596f572f4083092fbce542d61cf0a11ac5daf0737c0e203` | EFFECT_TRACK /`2E3` | `0x4098` | 128 | `2b7d1184c4cf5d532b4e66e2ab1c9cf1c1415a8b0d2e39a95fd57164a5d93b4a` |
| standalone-AMD | `data.cpk::model/weapon/wp91C_L.AMD` | `0x0` / `6c93aecc4ac47e34e596f572f4083092fbce542d61cf0a11ac5daf0737c0e203` | EFFECT_TRACK /`2E3` | `0x4130` | 128 | `5309188b7a31c9e48ce5fb4b7a2d592d4440f87d24f51ea73fb50fa21f22cffa` |
| standalone-AMD | `data.cpk::model/weapon/wp91C_R.AMD` | `0x0` / `97cde77e759b1aedd281b634a94e1ac6c1fa5999c6c4ded70e3f163391cc51f8` | EFFECT_TRACK /`2E3` | `0x4098` | 128 | `ecbde745d81331c06c375e33946449128956633510f2d9aa79208d8715d51c01` |
| standalone-AMD | `data.cpk::model/weapon/wp91C_R.AMD` | `0x0` / `97cde77e759b1aedd281b634a94e1ac6c1fa5999c6c4ded70e3f163391cc51f8` | EFFECT_TRACK /`2E3` | `0x4130` | 192 | `96fbecf13bcd21c86b587bfefa36dad34fb828ced505bdc63bbe84a29212400a` |
| standalone-AMD | `data.cpk::model/weapon/wp91D_L.AMD` | `0x0` / `5d95a055d5f59f0bc8896edec90be7151fd56d05f29057335d66822a0f40434a` | EFFECT_TRACK /`2E3` | `0x4FD8` | 128 | `d5e4e0a5d13fc4c4c3677557647d251f8771ef56a18655bec7329081c4114016` |
| standalone-AMD | `data.cpk::model/weapon/wp91D_L.AMD` | `0x0` / `5d95a055d5f59f0bc8896edec90be7151fd56d05f29057335d66822a0f40434a` | EFFECT_TRACK /`2E3` | `0x5070` | 128 | `aed6ac7a51dfb48a91c1bedc606e445043a27fb7f37dccc3ab8c99aaace585b7` |
| standalone-AMD | `data.cpk::model/weapon/wp91D_R.AMD` | `0x0` / `51948dff9b272489343aae862f1a0e1de433947c23a376a2770c0eea81a0a89b` | EFFECT_TRACK /`2E3` | `0x4718` | 128 | `0368466bd0331bae2612a505040f6198091eee52b998f27317fc7ebe6fb6759e` |
| standalone-AMD | `data.cpk::model/weapon/wp91D_R.AMD` | `0x0` / `51948dff9b272489343aae862f1a0e1de433947c23a376a2770c0eea81a0a89b` | EFFECT_TRACK /`2E3` | `0x47B0` | 192 | `b4cdc76c306c3990dc9dc6b5fbcf9f309bb5ce64e7ce8d5dd26d0589e6d8221c` |
| standalone-AMD | `data.cpk::model/weapon/wp91E_L.AMD` | `0x0` / `8d2d96a6f84816906137c1ac959de8bf61887c5308bcea9b93a942cd0fa5a1a2` | EFFECT_TRACK /`2E3` | `0x2AD8` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp91E_L.AMD` | `0x0` / `8d2d96a6f84816906137c1ac959de8bf61887c5308bcea9b93a942cd0fa5a1a2` | EFFECT_TRACK /`2E3` | `0x2B70` | 128 | `13266010084f7b39d5be44f3ffa00793dfa66afa077202a1bd551a197524f053` |
| standalone-AMD | `data.cpk::model/weapon/wp91E_R.AMD` | `0x0` / `385dbb2d95cbeb4a581d564fb5be18759010986bf90ed66e42b0a071d610da6c` | EFFECT_TRACK /`2E3` | `0x2AD8` | 128 | `976aa9dbfb8b687b5488fb84f1cffe4af45a2344b0dd85f5dd01ca4c9a7179ce` |
| standalone-AMD | `data.cpk::model/weapon/wp91E_R.AMD` | `0x0` / `385dbb2d95cbeb4a581d564fb5be18759010986bf90ed66e42b0a071d610da6c` | EFFECT_TRACK /`2E3` | `0x2B70` | 192 | `44ebd5dab372cacded37afc8186a9eb1105b52a56d19c3eebee778bd2eaf7447` |
| standalone-AMD | `data.cpk::model/weapon/wp929.AMD` | `0x0` / `d1975e53e0f01116f598468bd42952b090c9711cbb8bf45dbe5589117ec7e192` | EFFECT_TRACK /`2E3` | `0x8758` | 192 | `0a206e87c9a64dad7c458d67aca7e0c2faba8890cc5091fe1b6a72aa24e39dc6` |
| standalone-AMD | `data.cpk::model/weapon/wp92A.AMD` | `0x0` / `1af53b38767fbc3d853e334cc3c9f8814212ea2826f2a3e193aacb5bb21818d7` | EFFECT_TRACK /`2E3` | `0x9218` | 192 | `bde675542d4e7b30066caa3348ebf3bd394133c41bb49ae05e750359c0b41f33` |
| standalone-AMD | `data.cpk::model/weapon/wp92B.AMD` | `0x0` / `a5410bc2af8393117da206525065441720d413fe02c07d965c0d1892196461b2` | EFFECT_TRACK /`2E3` | `0xA158` | 192 | `af67c785084769e4ad8244ddfff4102ee0e5ebaa46b074e06243bcbe3a092d4f` |
| standalone-AMD | `data.cpk::model/weapon/wp92C.AMD` | `0x0` / `006f775b629c700843065e603a429014df98a53c7ff22f134c254f8c0c07e3c2` | EFFECT_TRACK /`2E3` | `0x9ED8` | 192 | `fea66c42a39bf5a3d9b80630343837d98c8209b0ced18a571435d3c83bfacb2e` |
| standalone-AMD | `data.cpk::model/weapon/wp92D.AMD` | `0x0` / `a2765f894896004d1527723e862790e8923c2c6e6c9423cf12555872ebbd8637` | EFFECT_TRACK /`2E3` | `0x8F58` | 192 | `c82437f9e6c4e31152fb2ca5cb49ec3cb86d8e5b7d117a8f35b95094604505da` |
| standalone-AMD | `data.cpk::model/weapon/wp92E.AMD` | `0x0` / `d3adff1106f81dd098fb93f534451c4f9bb74a2d388cc88ea4b18d3c1b427358` | EFFECT_TRACK /`2E3` | `0x8798` | 192 | `d30e67d88ce2cecb2f9ff4a6f5869adcf38ba45aeb3c3282ba7824ef2a1babc2` |
| standalone-AMD | `data.cpk::model/weapon/wp92F.AMD` | `0x0` / `8b357f3da58cd5768414fa45ac3a3ece3084d808acb408bdc647779e33cb9fa4` | EFFECT_TRACK /`2E3` | `0xA578` | 192 | `c837229093f6e0e5d151119053306860136a90f1d869fdf0b830309894f5d3a5` |
| standalone-AMD | `data.cpk::model/weapon/wp930.AMD` | `0x0` / `182ae7a7bed823fe715b4e02dc0bdb9fb3fe07b999937c652b65985fe3eb3e55` | EFFECT_TRACK /`2E3` | `0xA038` | 192 | `5074442ef19ba0f8d8499a323b6be5659bc271a2e994afa00daca4fb52f2c3e1` |
| standalone-AMD | `data.cpk::model/weapon/wp931.AMD` | `0x0` / `d3c22fa7bd6a803a00253dac02da5a92e4de0fbb858b668c25a968cda6c1626b` | EFFECT_TRACK /`2E3` | `0x8A58` | 192 | `714bfdc492e337fa21ab843188b2d5ae6b05865fbc115f8cd4d1f46a5c0d7c16` |
| standalone-AMD | `data.cpk::model/weapon/wp932.AMD` | `0x0` / `1e22f6c655384869b932c8196c4504e1d0b0adfce25242d5c7b244a012a82efd` | EFFECT_TRACK /`2E3` | `0xA818` | 192 | `7828804840746c5b3b96fba16e45c8b8e124a0232405c0625c619646372fe036` |
| standalone-AMD | `data.cpk::model/weapon/wp933.AMD` | `0x0` / `e9a69f628935a50e0186c395aaac1a49e9beabc93bd68fbcee1ac48d11b5be80` | EFFECT_TRACK /`2E3` | `0xAF98` | 192 | `513aafe91258c00983f9ccb34e2633240ce0638986500121d7ad62b416436eb8` |
| standalone-AMD | `data.cpk::model/weapon/wp951.AMD` | `0x0` / `a0538984940af79dbf1c86e482921da556196a4cc58c88c4c4edf87238987bce` | EFFECT_TRACK /`2E3` | `0x39F8` | 128 | `90310914d81347ccaca79634c5710935182413685ab205ef4a022e55cd4fe81f` |
| standalone-AMD | `data.cpk::model/weapon/wp952.AMD` | `0x0` / `cc4b959b5b8eaa57b5c960e3e275ebd8429527163ebe8b0f071f2ea8bf89ae15` | EFFECT_TRACK /`2E3` | `0x4E98` | 128 | `ac026058574b94d516ae60812225e87636e2b7b12809a0bc633d82e67541e6b8` |
| standalone-AMD | `data.cpk::model/weapon/wp953.AMD` | `0x0` / `5be044df847b43d7e33cd8d9f3b6f3a974870ac53a4a8f80cb7a81cfb584b0c2` | EFFECT_TRACK /`2E3` | `0x5DF8` | 128 | `82cc4f35f7604527b24d7394bb9ead4b2284f6f4bd7f44d9bac9d6c484bc3fa2` |
| standalone-AMD | `data.cpk::model/weapon/wp954.AMD` | `0x0` / `db7d53217342d8d89cb8647ab2d3f56e3b8f452f4dbce6aaf8595e96b45e1066` | EFFECT_TRACK /`2E3` | `0x3F78` | 128 | `0b94c6977d6aead35998404554129b2c4b9cfd7e38c108cbffd9c914c61d197a` |
| standalone-AMD | `data.cpk::model/weapon/wp954.AMD` | `0x0` / `db7d53217342d8d89cb8647ab2d3f56e3b8f452f4dbce6aaf8595e96b45e1066` | EFFECT_TRACK /`2E3` | `0x4010` | 128 | `755ec345852f04c096770297149f7dbe41569ca5b5ac2454a1c4ef169abf5459` |
| standalone-AMD | `data.cpk::model/weapon/wp954.AMD` | `0x0` / `db7d53217342d8d89cb8647ab2d3f56e3b8f452f4dbce6aaf8595e96b45e1066` | EFFECT_TRACK /`2E3` | `0x40A8` | 128 | `38c8abbdb673b5092d9cef047e71fbbf797728d0e566ab5a0055f90d4bbcf0e2` |
| standalone-AMD | `data.cpk::model/weapon/wp955.AMD` | `0x0` / `0fc74f68434bdd0376bd64a4ed770d92d657b40f6700c012ac1fb4891f986f42` | EFFECT_TRACK /`2E3` | `0x5538` | 128 | `ac026058574b94d516ae60812225e87636e2b7b12809a0bc633d82e67541e6b8` |
| standalone-AMD | `data.cpk::model/weapon/wp956.AMD` | `0x0` / `cae22d0b8e5ecddd8598b7ed46250e21954d63a16a7e8e9393d0b7a7d7e28b5f` | EFFECT_TRACK /`2E3` | `0x6818` | 128 | `a735a04e34c4b8ffc71c03961ad0c73655d01978cb895530d0ab66b98a9f3df7` |
| standalone-AMD | `data.cpk::model/weapon/wp957.AMD` | `0x0` / `c989153ea0e2aa1e702de3b315b60f47344ef8ff337cfda42f36d274ec9897ab` | EFFECT_TRACK /`2E3` | `0x4878` | 128 | `81fb3992323bee4ee35b4e08f854ba7b8ceb4353ffdcbc87e47d2219612ae4d8` |
| standalone-AMD | `data.cpk::model/weapon/wp958.AMD` | `0x0` / `2b39f797d46f75548fe68cc7d813ac087e6002709aaf4d966931b938bcd9be51` | EFFECT_TRACK /`2E3` | `0x6578` | 128 | `0977dc8432d79fa9f73f7baac6b605b928005dc9b3bc06934781da1f1cfae7be` |
| standalone-AMD | `data.cpk::model/weapon/wp959.AMD` | `0x0` / `cb21e0ee436ebf7a017831980d32fd80bd155cf7ef4cdc182fcb47ee11fd9de4` | EFFECT_TRACK /`2E3` | `0x6778` | 128 | `9a7a3f09f36696d894fe87f532e7e8ce52bb79bf458b7630095e773b3e85a7f4` |
| standalone-AMD | `data.cpk::model/weapon/wp95A.AMD` | `0x0` / `8d7ad46edaeb183c07a3aac61634175b0680259af87e38d7889c52cbdb0e5e37` | EFFECT_TRACK /`2E3` | `0x5258` | 128 | `560144cde843c49150a31e39034e47f5b7486c7d235a06fed50a45a43fbe5196` |
| standalone-AMD | `data.cpk::model/weapon/wp95B.AMD` | `0x0` / `682c2a921c4ac46dbfeae494f8bc98707a93c0df3d1f55ec56e658f306af65d0` | EFFECT_TRACK /`2E3` | `0x4238` | 128 | `d08e9f95ab6bb70341a99195f6468d45d16ca5b0b9493d6a57a3f4a3abf03b75` |
| standalone-AMD | `data.cpk::model/weapon/wp95C.AMD` | `0x0` / `79eb5096165e730f8d34deca831e40aa206348ed6c4771f76ce48c7dd07e40c7` | EFFECT_TRACK /`2E3` | `0x35F8` | 128 | `36763c6a763c17a6c360e8bd0f8e4114f09673ee9fee03e8cf2f52dc4935a8e9` |
| standalone-AMD | `data.cpk::model/weapon/wp979.AMD` | `0x0` / `db1e626a30ce764547afc09ef0746b7e3317e801250e9824682e0f30f0ba2af1` | EFFECT_TRACK /`2E3` | `0x59F8` | 128 | `9ba893b23f7996800fa799e08175feaa7bc79501bb5994f47ca56585ed4f482d` |
| standalone-AMD | `data.cpk::model/weapon/wp979.AMD` | `0x0` / `db1e626a30ce764547afc09ef0746b7e3317e801250e9824682e0f30f0ba2af1` | EFFECT_TRACK /`2E3` | `0x5A90` | 256 | `c064aafce4b3869d543f3fd11f65f9464676ead9d4bb62eb1958877cf4c78421` |
| standalone-AMD | `data.cpk::model/weapon/wp97A.AMD` | `0x0` / `72b3a0b68dbc02753637d4c39eeeb126ab988a1aab36c92d0d6475c1a0ee7035` | EFFECT_TRACK /`2E3` | `0x4AD8` | 128 | `5ef5cbf9dbbccbcaa28aba6c9d650a07cadf208bd38dc632edcdc73bb7035345` |
| standalone-AMD | `data.cpk::model/weapon/wp97A.AMD` | `0x0` / `72b3a0b68dbc02753637d4c39eeeb126ab988a1aab36c92d0d6475c1a0ee7035` | EFFECT_TRACK /`2E3` | `0x4B70` | 256 | `c064aafce4b3869d543f3fd11f65f9464676ead9d4bb62eb1958877cf4c78421` |
| standalone-AMD | `data.cpk::model/weapon/wp97B.AMD` | `0x0` / `3b960bfdf58a6c0a82592aaa80445bf9b56916c842bbc7db59d4e3315220386e` | EFFECT_TRACK /`2E3` | `0x75B8` | 256 | `4ac0e8cec51475694c821ab1b91128817e9da8c584f7b1943e027aa3af941f1a` |
| standalone-AMD | `data.cpk::model/weapon/wp97B.AMD` | `0x0` / `3b960bfdf58a6c0a82592aaa80445bf9b56916c842bbc7db59d4e3315220386e` | EFFECT_TRACK /`2E3` | `0x76D0` | 672 | `2139634a14bb162ce705ad572ee97fc7ee79b77c4d16850ac8f384058d432c5d` |
| standalone-AMD | `data.cpk::model/weapon/wp97C.AMD` | `0x0` / `3ae201adcdcf7996aa7beecf870629768510c0364057b12bbfee95724b61f3b2` | EFFECT_TRACK /`2E3` | `0x5B98` | 128 | `a768da615cc4f2114f89ff954c74756539b36b14265ac47481af0d0a223533ec` |
| standalone-AMD | `data.cpk::model/weapon/wp97C.AMD` | `0x0` / `3ae201adcdcf7996aa7beecf870629768510c0364057b12bbfee95724b61f3b2` | EFFECT_TRACK /`2E3` | `0x5C30` | 256 | `b43bc0ebf5d8288e47602b6e99f22b40067e25cf7420c0833258ecffc39fed04` |
| standalone-AMD | `data.cpk::model/weapon/wp97D.AMD` | `0x0` / `3a5b5a1f1b5e80a655d4cc197c89c5488f84b4fa4a266e41f812f4718f71f727` | EFFECT_TRACK /`2E3` | `0x47D8` | 128 | `e2693d0a599cd135e24187b26f92d2ec647fd6698706d8534ecccd879bbe984f` |
| standalone-AMD | `data.cpk::model/weapon/wp97D.AMD` | `0x0` / `3a5b5a1f1b5e80a655d4cc197c89c5488f84b4fa4a266e41f812f4718f71f727` | EFFECT_TRACK /`2E3` | `0x4870` | 256 | `e048081d4d2fbaa2b55642e09b3dfdb97368f531310d56d6754afc732c264b32` |
| standalone-AMD | `data.cpk::model/weapon/wp97E.AMD` | `0x0` / `1d4bbc46709fbfd1cd33dc8c76c4e4e840fc45254b7ec8e5f261226fa9256ae3` | EFFECT_TRACK /`2E3` | `0x49B8` | 128 | `5f080a2c78f8d7ac07a8055952a43c7cac24c9c4e48bc38dff7e6904f7ebc02b` |
| standalone-AMD | `data.cpk::model/weapon/wp97E.AMD` | `0x0` / `1d4bbc46709fbfd1cd33dc8c76c4e4e840fc45254b7ec8e5f261226fa9256ae3` | EFFECT_TRACK /`2E3` | `0x4A50` | 256 | `8749068f495c5e23ed4e02a3e04e80cae77e02a79b9b8bd7651a2a5ae60c13e2` |
| standalone-AMD | `data.cpk::model/weapon/wp97F.AMD` | `0x0` / `189cb5637c68a0b3dcc24d5854385a97834a6b46acda2abbca3cb29f00960b83` | EFFECT_TRACK /`2E3` | `0x5FD8` | 128 | `9ec16cfc100537e82fe805c587663e99f6e8ad1909f43f332d945fb472422d13` |
| standalone-AMD | `data.cpk::model/weapon/wp97F.AMD` | `0x0` / `189cb5637c68a0b3dcc24d5854385a97834a6b46acda2abbca3cb29f00960b83` | EFFECT_TRACK /`2E3` | `0x6070` | 256 | `3a1f224b54c6283616c7116981e9cde36a9f25c775f318f18f314b0f3473205f` |
| standalone-AMD | `data.cpk::model/weapon/wp980.AMD` | `0x0` / `13c1a4226c0f25211007d39ab53d3b97c58a2bd1d7dfcc375c6fc7fe3bdd4df5` | EFFECT_TRACK /`2E3` | `0x47F8` | 128 | `c8ccba8abcc2e5b8ed7ec96e599b4570fb5add7f31c6123ad320e5d7df2fcd27` |
| standalone-AMD | `data.cpk::model/weapon/wp980.AMD` | `0x0` / `13c1a4226c0f25211007d39ab53d3b97c58a2bd1d7dfcc375c6fc7fe3bdd4df5` | EFFECT_TRACK /`2E3` | `0x4890` | 256 | `c037967bc3f446430669d2596d66b2a5cd7dc8d7994a726c453b11737fd80794` |
| standalone-AMD | `data.cpk::model/weapon/wp982.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x4F78` | 128 | `c1089093e72a1eeeb3c44fb7c13846de9fe388d286c2d1145a72746a374c627a` |
| standalone-AMD | `data.cpk::model/weapon/wp982.AMD` | `0x0` / `2c7839769c21d224635fd30388f6a3e039e282e4b23c27728bc8de8b6a495cef` | EFFECT_TRACK /`2E3` | `0x5010` | 256 | `b1b261c1a6111a2855d027af1edb4b41bb9db885c50557b37a84d1324bc41b74` |
| standalone-AMD | `data.cpk::model/weapon/wp983_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp983_L.AMD` | `0x0` / `1ee612b860439fff81ee8d739cf55285807a695537db2ed308e6bc5acddbc5a0` | EFFECT_TRACK /`2E3` | `0x4110` | 128 | `2b2d8d6bf6c30accc4a34e7cae7403ace06eb8eb5d02489e6a6b7cd703f631f2` |
| standalone-AMD | `data.cpk::model/weapon/wp983_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4078` | 128 | `68c1b2b61ff5a681ed3f17d79d16c7bf85e8027b233169f714367a78379b994c` |
| standalone-AMD | `data.cpk::model/weapon/wp983_R.AMD` | `0x0` / `e44fdfe4d9973ed23f921ce85d1540598e1154b1c171b8faaa0d9bb0c561809d` | EFFECT_TRACK /`2E3` | `0x4110` | 192 | `f2c434cebc0c85adf6804b0cd45ce002da56883b1206ed8179fe92c21e5b2ee4` |
| standalone-AMD | `data.cpk::model/weapon/wp985.AMD` | `0x0` / `cb784800df983cd0ea82b5d1f625685500cb8206e5e2a813d0e04cf2bb199f30` | EFFECT_TRACK /`2E3` | `0x8818` | 192 | `9cb01954ef3e753f326c94f995e59249dce9afc99979903292847fd2cb723ad2` |
| standalone-AMD | `data.cpk::model/weapon/wp986.AMD` | `0x0` / `c04c6a9cabc8cf611e474fe8197598ed34498e20cb2dbac3dd7a9c30b0dcd45c` | EFFECT_TRACK /`2E3` | `0x3B18` | 128 | `191df17720c8175f58f4f1cc03179d63e4e1548456a83d2a2bf8f53a67c4df5c` |
| standalone-AMD | `data.cpk::model/weapon/wp988.AMD` | `0x0` / `a176653980b5603cb584d9092c3acf9f488f40fd073bddf64ec37a41844c3b0e` | EFFECT_TRACK /`2E3` | `0x5058` | 256 | `c08ece06db17f19bb3091af912982db0d0a2f2a9a605ec6e51418b37625ed899` |
| standalone-AMD | `data.cpk::model/weapon/wp988.AMD` | `0x0` / `a176653980b5603cb584d9092c3acf9f488f40fd073bddf64ec37a41844c3b0e` | EFFECT_TRACK /`2E3` | `0x5170` | 672 | `167ffb5d91e96f04dbf78e66e7e22a1196af8884a660f8199c26f71b8d942415` |

## Recursive EPL dependency closure

The210 distinct EPL-member templates were bounded-decoded through nested EPL/EP adjuncts; all434 logical attached-EPL members expand to1120 nonempty adjunct/helper-inline spans below. This is a separate denominator from the core annex. Additional AMD models reached through those EPLs have five distinct hashes: all have exactly one MODEL_DATA/101 member, no further EFFECT_* children and no wrapper suffix. Bounds/hash/assertion pass had zero exceptions. The other referenced P2A/TLP0/GMO/image streams use the existing M8f/M8a/M8c grammars; no new magic family was found in this closure.

| Adjunct/helper family | Logical spans | Distinct SHA-256 |
|---|---:|---:|
| 1 | 142 | 23 |
| 2 | 8 | 6 |
| 3 | 119 | 17 |
| 4 | 844 | 9 |
| 5 | 2 | 1 |
| 6 | 2 | 2 |
| 7 | 1 | 1 |
| helper-inline | 2 | 1 |

Complete extra dependency spans follow. Offsets are relative to the named outer root file, including AMD-member header and EPL-relative additions; they are not native pointers.

| Domain | Root path | Offset | Adjunct kind | Bytes | SHA-256 |
|---|---|---:|---|---:|---|
| core-model-adjunct-AMD | `data.cpk::skill/15D.pac::15D.BED` | `0x3D48C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| core-model-adjunct-AMD | `data.cpk::skill/15D.pac::15D.BED` | `0x3D5BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| core-model-adjunct-AMD | `data.cpk::skill/15D.pac::15D.BED` | `0x3D68C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| core-model-adjunct-AMD | `data.cpk::skill/15D.pac::15D.BED` | `0x3D7BC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/LIGHTNING.AMD` | `0x5FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/LIGHTNING.AMD` | `0x72C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/LIGHTNING.AMD` | `0x85C` | 4 | 4 | `075de2b906dbd7066da008cab735bee896370154603579a50122f9b88545bd45` |
| standalone-AMD | `data.cpk::field/L_FLASH.AMD` | `0x4DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/bug.AMD` | `0x5A7C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::field/bug.AMD` | `0x5BAC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::field/grmd/fobj102.AMD` | `0x149C` | 1 | 640 | `d2ae2b2db1b14087708148b50e54c53ee51493a3930bf9d98dce2f5658d746e9` |
| standalone-AMD | `data.cpk::field/grmd/fobj102.AMD` | `0x182C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/grmd/fobj102.AMD` | `0x1AF4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x6A1C` | 3 | 21472 | `501b7ae9d83f0fbf84b6edd0d15b8a28b19e9a9f7f73c1070c3e997eca853b2c` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0xC034` | 3 | 23520 | `b9cd0b889f39f4d9bb8b40cd4c40c39a68fec3fc3aba54b9571a69297a56699e` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x11E4C` | 3 | 22208 | `5786d703458f0b1887ca4ae6eb4078399b3d180632e6b557227209b2e7c6feec` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x17744` | 3 | 18880 | `66fe50479bfff40a1232ecb98a2264ea0e718ab6a92f188e9942e75ad0dd1799` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x1C48C` | 1 | 2176 | `4e972cd36cdd4902b459a7fd5206bf2b79987abab1e3d4e45a9788d979d6a9aa` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x1CDCC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/grmd/fobj103.AMD` | `0x1D084` | 1 | 640 | `d2ae2b2db1b14087708148b50e54c53ee51493a3930bf9d98dce2f5658d746e9` |
| standalone-AMD | `data.cpk::field/pack/f001_001_rmd.arc::m001_006.AMD` | `0x3DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f001_001_rmd.arc::m001_017.AMD` | `0x4DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f004_003.arc::f004_003.AMD` | `0xD23BC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::field/pack/f006_001_rmd.arc::m006_011.AMD` | `0x785C` | 3 | 1540 | `911c2fcd47abe8a806765ce4c169449f99e9de64822534572b1abe76917efe25` |
| standalone-AMD | `data.cpk::field/pack/f006_001_rmd.arc::m006_016.AMD` | `0xB28BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_002_rmd.arc::m006_016.AMD` | `0xB28BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_003_rmd.arc::m006_016.AMD` | `0xB28BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_004_rmd.arc::m006_041.AMD` | `0x955C` | 3 | 1540 | `911c2fcd47abe8a806765ce4c169449f99e9de64822534572b1abe76917efe25` |
| standalone-AMD | `data.cpk::field/pack/f006_004_rmd.arc::m006_044.AMD` | `0x1B71BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_005_rmd.arc::m006_053.AMD` | `0x1B461C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_006_rmd.arc::m006_611.AMD` | `0x149C` | 1 | 640 | `d2ae2b2db1b14087708148b50e54c53ee51493a3930bf9d98dce2f5658d746e9` |
| standalone-AMD | `data.cpk::field/pack/f006_006_rmd.arc::m006_611.AMD` | `0x182C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_006_rmd.arc::m006_611.AMD` | `0x1AF4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_006_rmd.arc::m006_613.AMD` | `0x4347C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_007_rmd.arc::m006_077.AMD` | `0x3569C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_008_rmd.arc::m006_083.AMD` | `0x1B715C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_009.arc::f006_009.AMD` | `0x13951C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f006_010_rmd.arc::m006_104.AMD` | `0x4FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_013_rmd.arc::m006_137.AMD` | `0x3513C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f006_015_rmd.arc::m006_156.AMD` | `0xDB3C` | 3 | 1540 | `911c2fcd47abe8a806765ce4c169449f99e9de64822534572b1abe76917efe25` |
| standalone-AMD | `data.cpk::field/pack/f006_020.arc::f006_020.AMD` | `0x17677C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f007_001_rmd.arc::m007_011.AMD` | `0x7F9C` | 3 | 1540 | `911c2fcd47abe8a806765ce4c169449f99e9de64822534572b1abe76917efe25` |
| standalone-AMD | `data.cpk::field/pack/f007_002_rmd.arc::m007_122.AMD` | `0x52EC` | 1 | 5184 | `05e5ca2300dcdf2034fa88304a76dd2a3a74df9aabcf137440395049bccf43d3` |
| standalone-AMD | `data.cpk::field/pack/f007_002_rmd.arc::m007_122.AMD` | `0x67FC` | 1 | 5184 | `05e5ca2300dcdf2034fa88304a76dd2a3a74df9aabcf137440395049bccf43d3` |
| standalone-AMD | `data.cpk::field/pack/f007_002_rmd.arc::m007_122.AMD` | `0x7CDC` | 3 | 6316 | `cfa59f764f9afde985fa200618f150d72549403f15c5851477b3435ac47fc954` |
| standalone-AMD | `data.cpk::field/pack/f007_002_rmd.arc::m007_126.AMD` | `0xD32DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f007_003_rmd.arc::m007_032.AMD` | `0x15B4C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f007_003_rmd.arc::m007_032.AMD` | `0x15E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f007_003_rmd.arc::m007_315.AMD` | `0xAC2DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_001_rmd.arc::m008_005.AMD` | `0x5FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_001_rmd.arc::m008_005.AMD` | `0x72C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_001_rmd.arc::m008_005.AMD` | `0x85C` | 4 | 4 | `075de2b906dbd7066da008cab735bee896370154603579a50122f9b88545bd45` |
| standalone-AMD | `data.cpk::field/pack/f008_001_rmd.arc::m008_013.AMD` | `0x5649C` | 3 | 1540 | `911c2fcd47abe8a806765ce4c169449f99e9de64822534572b1abe76917efe25` |
| standalone-AMD | `data.cpk::field/pack/f008_002_rmd.arc::m008_022.AMD` | `0x4A21C` | 3 | 1540 | `911c2fcd47abe8a806765ce4c169449f99e9de64822534572b1abe76917efe25` |
| standalone-AMD | `data.cpk::field/pack/f008_002_rmd.arc::m008_027.AMD` | `0x149C` | 1 | 640 | `d2ae2b2db1b14087708148b50e54c53ee51493a3930bf9d98dce2f5658d746e9` |
| standalone-AMD | `data.cpk::field/pack/f008_002_rmd.arc::m008_027.AMD` | `0x182C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_002_rmd.arc::m008_027.AMD` | `0x1AF4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_003.arc::f008_003.AMD` | `0xD33DC` | 1 | 8320 | `4b76242a092d294621f7b156aea9e1b15b4d02a945a0529bea440690e6258c65` |
| standalone-AMD | `data.cpk::field/pack/f008_004.arc::f008_004.AMD` | `0x13B1DC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::field/pack/f008_004.arc::f008_004.AMD` | `0x13B30C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_004.arc::f008_004.AMD` | `0x13B43C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_053.AMD` | `0x989C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_054.AMD` | `0x949C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_055.AMD` | `0x90FC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_056.AMD` | `0x983C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f008_005_rmd.arc::m008_057.AMD` | `0x8A9C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f008_006.arc::f008_006.AMD` | `0x164CFC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f008_006.arc::f008_006.AMD` | `0x164FB4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_010_rmd.arc::m008_005.AMD` | `0x5FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_010_rmd.arc::m008_005.AMD` | `0x72C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_010_rmd.arc::m008_005.AMD` | `0x85C` | 4 | 4 | `075de2b906dbd7066da008cab735bee896370154603579a50122f9b88545bd45` |
| standalone-AMD | `data.cpk::field/pack/f008_010_rmd.arc::m008_013.AMD` | `0x5649C` | 3 | 1540 | `911c2fcd47abe8a806765ce4c169449f99e9de64822534572b1abe76917efe25` |
| standalone-AMD | `data.cpk::field/pack/f008_011.arc::f008_011.AMD` | `0xFDC7C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f008_011.arc::f008_011.AMD` | `0xFDF34` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f008_015.arc::f008_015.AMD` | `0x8A19C` | 1 | 8320 | `4b76242a092d294621f7b156aea9e1b15b4d02a945a0529bea440690e6258c65` |
| standalone-AMD | `data.cpk::field/pack/f009_001_rmd.arc::m009_002.AMD` | `0x41C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f009_004_rmd.arc::m009_044.AMD` | `0x446FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f010_001_rmd.arc::m010_011.AMD` | `0xE4A1C` | 3 | 12324 | `d37bd1914592ae1dbff86033b679132af70ccd3ca7679f4aa788efd8995338e4` |
| standalone-AMD | `data.cpk::field/pack/f010_001_rmd.arc::m010_012.AMD` | `0x7F07C` | 3 | 5148 | `c060378015c1366617c83981df67ff71b3741cfd796fed21ef6d90e7911bc5c2` |
| standalone-AMD | `data.cpk::field/pack/f012_002_rmd.arc::m012_014.AMD` | `0x2B7FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f013_008_rmd.arc::m013_081.AMD` | `0x9D49C` | 3 | 12324 | `d37bd1914592ae1dbff86033b679132af70ccd3ca7679f4aa788efd8995338e4` |
| standalone-AMD | `data.cpk::field/pack/f013_008_rmd.arc::m013_082.AMD` | `0x7F1FC` | 3 | 5340 | `b118e1ece33a9071ae128febf7b436ee9d6af918d442d485d8f67ffd830f952c` |
| standalone-AMD | `data.cpk::field/pack/f013_008_rmd.arc::m013_082.AMD` | `0x8083C` | 3 | 5340 | `b118e1ece33a9071ae128febf7b436ee9d6af918d442d485d8f67ffd830f952c` |
| standalone-AMD | `data.cpk::field/pack/f015_001.arc::f015_001.AMD` | `0x17B59C` | 7 | 78816 | `bd0447963b8891e487cfa137491236b4d9da72a25fafb5833fd536bdb20a8fed` |
| standalone-AMD | `data.cpk::field/pack/f015_001.arc::f015_001.AMD` | `0x18EA9C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f015_003.arc::f015_003.AMD` | `0xE183C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f015_003.arc::f015_003.AMD` | `0xE196C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f016_004_rmd.arc::m016_040.AMD` | `0x839C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::field/pack/f017_001_rmd.arc::m017_011.AMD` | `0x817C` | 5 | 6396 | `dfa43934dff4b87a2246869eb7b316b2746d8ef49f98248411aa21a557e00196` |
| standalone-AMD | `data.cpk::field/pack/f017_001_rmd.arc::m017_011.AMD` | `0x821C` | 3 | 6236 | `c4c944f0008dbb20d51ac3df7ddcef0ce0c8771330457d023888db858e1c344d` |
| standalone-AMD | `data.cpk::field/pack/f017_002_rmd.arc::m017_012.AMD` | `0x819C` | 5 | 6396 | `dfa43934dff4b87a2246869eb7b316b2746d8ef49f98248411aa21a557e00196` |
| standalone-AMD | `data.cpk::field/pack/f017_002_rmd.arc::m017_012.AMD` | `0x823C` | 3 | 6236 | `c4c944f0008dbb20d51ac3df7ddcef0ce0c8771330457d023888db858e1c344d` |
| standalone-AMD | `data.cpk::field/pack/f017_007.arc::f017_007.AMD` | `0xEB43C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::field/pack/f018_001_rmd.arc::m018_001.AMD` | `0x149C` | 1 | 640 | `d2ae2b2db1b14087708148b50e54c53ee51493a3930bf9d98dce2f5658d746e9` |
| standalone-AMD | `data.cpk::field/pack/f018_001_rmd.arc::m018_001.AMD` | `0x182C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f018_001_rmd.arc::m018_001.AMD` | `0x1AF4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f018_003_rmd.arc::m018_034.AMD` | `0x10BC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::field/pack/f018_003_rmd.arc::m018_034.AMD` | `0x11EC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f018_004_rmd.arc::m018_041.AMD` | `0xD71C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f020_001.arc::f020_001.AMD` | `0x234CFC` | 1 | 2176 | `e198631bb1f3b94f33818c7df6bfb9390cbd7ef0f10a7a0f839afaad07dae11c` |
| standalone-AMD | `data.cpk::field/pack/f021_001.arc::f021_001.AMD` | `0x2342CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f021_001_rmd.arc::fobj102.AMD` | `0x149C` | 1 | 640 | `d2ae2b2db1b14087708148b50e54c53ee51493a3930bf9d98dce2f5658d746e9` |
| standalone-AMD | `data.cpk::field/pack/f021_001_rmd.arc::fobj102.AMD` | `0x182C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f021_001_rmd.arc::fobj102.AMD` | `0x1AF4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f024_001.arc::f024_001.AMD` | `0x1026DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::field/pack/f024_002.arc::f024_002.AMD` | `0x181E1C` | 4 | 4 | `67abdd721024f0ff4e0b3f4c2fc13bc5bad42d0b7851d456d88d203d15aaa450` |
| standalone-AMD | `data.cpk::field/pack/f025_001.arc::f025_001.AMD` | `0x14173C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::field/pack/f030_002.arc::f030_002.AMD` | `0x10B06C` | 1 | 17472 | `f5603b261bc86fa8478b13ce66db0c4efb072bd745e0aecb1127c9b25d32b983` |
| standalone-AMD | `data.cpk::field/pack/f030_002.arc::f030_002.AMD` | `0x10F764` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f030_002.arc::f030_002.AMD` | `0x10F824` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f031_001.arc::f031_001.AMD` | `0x34F31C` | 2 | 66976 | `6382da5e677b84afb91c33e6e2179016eb4026dcc05f7819ec0491a7e77ddc01` |
| standalone-AMD | `data.cpk::field/pack/f031_002.arc::f031_002.AMD` | `0x313FFC` | 3 | 3260 | `fff5738e35df6b43f4af278d2e048566be89c3fc3d9311559f8e2f37488535f1` |
| standalone-AMD | `data.cpk::field/pack/f031_002.arc::f031_002.AMD` | `0x314FB4` | 3 | 3260 | `fff5738e35df6b43f4af278d2e048566be89c3fc3d9311559f8e2f37488535f1` |
| standalone-AMD | `data.cpk::field/pack/f048_000.arc::f048_001.AMD` | `0x353DC` | 1 | 2176 | `f4e4c24f179da1c90f65b75005aa733dfcb610c89feb0458254bb99a0982ce98` |
| standalone-AMD | `data.cpk::field/pack/f048_000.arc::f048_007.AMD` | `0x3A33C` | 1 | 2176 | `f4e4c24f179da1c90f65b75005aa733dfcb610c89feb0458254bb99a0982ce98` |
| standalone-AMD | `data.cpk::field/pack/f048_001.arc::f048_008.AMD` | `0x3A29C` | 1 | 2176 | `f4e4c24f179da1c90f65b75005aa733dfcb610c89feb0458254bb99a0982ce98` |
| standalone-AMD | `data.cpk::field/pack/f100_002.arc::f100_002.AMD` | `0x286DC` | 1 | 8320 | `d284c3760f65847533488f30ff0d5b667b586e0a24f96a7bc3290c9709936b06` |
| standalone-AMD | `data.cpk::field/pack/f100_002.arc::f100_002.AMD` | `0x2A87C` | 1 | 8320 | `d284c3760f65847533488f30ff0d5b667b586e0a24f96a7bc3290c9709936b06` |
| standalone-AMD | `data.cpk::field/pack/f100_003.arc::f100_003.AMD` | `0x43C7C` | 1 | 2176 | `f4e4c24f179da1c90f65b75005aa733dfcb610c89feb0458254bb99a0982ce98` |
| standalone-AMD | `data.cpk::field/pack/f100_003.arc::f100_003.AMD` | `0x447F4` | 4 | 4 | `67abdd721024f0ff4e0b3f4c2fc13bc5bad42d0b7851d456d88d203d15aaa450` |
| standalone-AMD | `data.cpk::field/pack/f222_001.arc::f222_001.AMD` | `0xD25DC` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f222_002.arc::f222_002.AMD` | `0x87B1C` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f222_003.arc::f222_003.AMD` | `0x4E5C` | 1 | 8320 | `d284c3760f65847533488f30ff0d5b667b586e0a24f96a7bc3290c9709936b06` |
| standalone-AMD | `data.cpk::field/pack/f222_003.arc::f222_003.AMD` | `0x6FFC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/f240_001_rmd.arc::m240_001.AMD` | `0x37EFC` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f240_002.arc::f240_002.AMD` | `0xA5A5C` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f240_003.arc::f240_003.AMD` | `0xD3AFC` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f241_001.arc::f241_001.AMD` | `0xC547C` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f241_002.arc::f241_002.AMD` | `0xBB27C` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f242_001.arc::f242_001.AMD` | `0xB15C` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f242_002.arc::f242_002.AMD` | `0x847FC` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f242_003.arc::f242_003.AMD` | `0x816BC` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f244_001.arc::f244_001.AMD` | `0xC239C` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f244_003.arc::f244_003.AMD` | `0x4B21C` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f245_001.arc::f245_001.AMD` | `0xE56FC` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f245_002.arc::f245_002.AMD` | `0xC42DC` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f246_001.arc::f246_001.AMD` | `0xBD61C` | 3 | 68016 | `4c652df2515ebe8812abf23010b170ec666b6bc91841eb4200f4ea2cc44ae5b0` |
| standalone-AMD | `data.cpk::field/pack/f248_001.arc::f248_001.AMD` | `0x161FFC` | 2 | 66976 | `6382da5e677b84afb91c33e6e2179016eb4026dcc05f7819ec0491a7e77ddc01` |
| standalone-AMD | `data.cpk::field/pack/object.arc::LIGHTNING.AMD` | `0x5FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/object.arc::LIGHTNING.AMD` | `0x72C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::field/pack/object.arc::LIGHTNING.AMD` | `0x85C` | 4 | 4 | `075de2b906dbd7066da008cab735bee896370154603579a50122f9b88545bd45` |
| standalone-AMD | `data.cpk::field/pack/object.arc::L_FLASH.AMD` | `0x4DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/npc2/n19301_0.AMD` | `0x31CAC` | 1 | 17472 | `3ae6c24a479b079089abb6d35399546a716e9cebaec9da5efae679146a092cd0` |
| standalone-AMD | `data.cpk::model/npc2/n19601_0.AMD` | `0x3E61C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/npc2/n19601_0.AMD` | `0x3E6CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/npc2/n19651_0.AMD` | `0x39CDC` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/npc2/n19651_0.AMD` | `0x3BEF4` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/npc2/n23801_0.AMD` | `0x629C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/npc2/n23801_0.AMD` | `0x64DC` | 2 | 17568 | `99e656e42327e726e1fa6fc550695b49873b06e2e68ddc621693319456ddcaa2` |
| standalone-AMD | `data.cpk::model/npc2/n23801_0.AMD` | `0xAA8C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/npc2/n23801_0.AMD` | `0xABBC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/npc2/n23891_0.AMD` | `0x41A2C` | 1 | 5184 | `05e5ca2300dcdf2034fa88304a76dd2a3a74df9aabcf137440395049bccf43d3` |
| standalone-AMD | `data.cpk::model/npc2/n23891_0.AMD` | `0x42F3C` | 1 | 5184 | `05e5ca2300dcdf2034fa88304a76dd2a3a74df9aabcf137440395049bccf43d3` |
| standalone-AMD | `data.cpk::model/npc2/n23891_0.AMD` | `0x4441C` | 3 | 6316 | `cfa59f764f9afde985fa200618f150d72549403f15c5851477b3435ac47fc954` |
| standalone-AMD | `data.cpk::model/npc2/n23901_0.AMD` | `0x41A0C` | 1 | 5184 | `05e5ca2300dcdf2034fa88304a76dd2a3a74df9aabcf137440395049bccf43d3` |
| standalone-AMD | `data.cpk::model/npc2/n23901_0.AMD` | `0x42F1C` | 1 | 5184 | `05e5ca2300dcdf2034fa88304a76dd2a3a74df9aabcf137440395049bccf43d3` |
| standalone-AMD | `data.cpk::model/npc2/n23901_0.AMD` | `0x443FC` | 3 | 6316 | `cfa59f764f9afde985fa200618f150d72549403f15c5851477b3435ac47fc954` |
| standalone-AMD | `data.cpk::model/npc2/n23911_0.AMD` | `0x111EC` | 1 | 5184 | `05e5ca2300dcdf2034fa88304a76dd2a3a74df9aabcf137440395049bccf43d3` |
| standalone-AMD | `data.cpk::model/npc2/n23911_0.AMD` | `0x126FC` | 1 | 5184 | `05e5ca2300dcdf2034fa88304a76dd2a3a74df9aabcf137440395049bccf43d3` |
| standalone-AMD | `data.cpk::model/npc2/n23911_0.AMD` | `0x13BDC` | 3 | 6316 | `cfa59f764f9afde985fa200618f150d72549403f15c5851477b3435ac47fc954` |
| standalone-AMD | `data.cpk::model/npc2/n24073_0.AMD` | `0x93C` | 2 | 5280 | `a53e95a5613df80a1399b649ef6055b6d08586031260ffb24fdbddd8df746f03` |
| standalone-AMD | `data.cpk::model/npc2/n24073_0.AMD` | `0x1EFC` | 1 | 5184 | `7829293e0ee3d126fd4e3ec95dafea90ade3eca0be465146e6c32b600f0b90e9` |
| standalone-AMD | `data.cpk::model/npc2/n24670_0.AMD` | `0x87C` | 1 | 5184 | `7829293e0ee3d126fd4e3ec95dafea90ade3eca0be465146e6c32b600f0b90e9` |
| standalone-AMD | `data.cpk::model/npc2/n5151_0.AMD` | `0x3CCFC` | 1 | 5184 | `0179fdedb9267047d7fae2f6d8dc98399eb6dc25979538d61d74e8bb777f3c29` |
| standalone-AMD | `data.cpk::model/npc2/n5151_0.AMD` | `0x3E25C` | 1 | 5184 | `cc5cefb1380cc85ce0dfccb314dd967a7c584771b0b9a8e396ac60cccfefb687` |
| standalone-AMD | `data.cpk::model/npc2/n5251_0.AMD` | `0x40BDC` | 1 | 5184 | `0179fdedb9267047d7fae2f6d8dc98399eb6dc25979538d61d74e8bb777f3c29` |
| standalone-AMD | `data.cpk::model/npc2/n5251_0.AMD` | `0x4213C` | 1 | 5184 | `cc5cefb1380cc85ce0dfccb314dd967a7c584771b0b9a8e396ac60cccfefb687` |
| standalone-AMD | `data.cpk::model/npc2/n5301_0.AMD` | `0x604BC` | 1 | 5184 | `0179fdedb9267047d7fae2f6d8dc98399eb6dc25979538d61d74e8bb777f3c29` |
| standalone-AMD | `data.cpk::model/npc2/n5301_0.AMD` | `0x61A1C` | 1 | 5184 | `cc5cefb1380cc85ce0dfccb314dd967a7c584771b0b9a8e396ac60cccfefb687` |
| standalone-AMD | `data.cpk::model/npc2/n5351_0.AMD` | `0x4B1BC` | 1 | 5184 | `0179fdedb9267047d7fae2f6d8dc98399eb6dc25979538d61d74e8bb777f3c29` |
| standalone-AMD | `data.cpk::model/npc2/n5351_0.AMD` | `0x4C71C` | 1 | 5184 | `cc5cefb1380cc85ce0dfccb314dd967a7c584771b0b9a8e396ac60cccfefb687` |
| standalone-AMD | `data.cpk::model/npc2/n5401_0.AMD` | `0x3987C` | 1 | 5184 | `0179fdedb9267047d7fae2f6d8dc98399eb6dc25979538d61d74e8bb777f3c29` |
| standalone-AMD | `data.cpk::model/npc2/n5401_0.AMD` | `0x3ADDC` | 1 | 5184 | `cc5cefb1380cc85ce0dfccb314dd967a7c584771b0b9a8e396ac60cccfefb687` |
| standalone-AMD | `data.cpk::model/npc2/n5501_0.AMD` | `0x2125C` | 1 | 5184 | `0179fdedb9267047d7fae2f6d8dc98399eb6dc25979538d61d74e8bb777f3c29` |
| standalone-AMD | `data.cpk::model/npc2/n5501_0.AMD` | `0x227BC` | 1 | 5184 | `cc5cefb1380cc85ce0dfccb314dd967a7c584771b0b9a8e396ac60cccfefb687` |
| standalone-AMD | `data.cpk::model/npc2/n5551_0.AMD` | `0x346FC` | 1 | 5184 | `0179fdedb9267047d7fae2f6d8dc98399eb6dc25979538d61d74e8bb777f3c29` |
| standalone-AMD | `data.cpk::model/npc2/n5551_0.AMD` | `0x35C5C` | 1 | 5184 | `cc5cefb1380cc85ce0dfccb314dd967a7c584771b0b9a8e396ac60cccfefb687` |
| standalone-AMD | `data.cpk::model/npc2/n5602_0.AMD` | `0x31E7C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/npc2/n5602_0.AMD` | `0x31FAC` | 1 | 17472 | `dde0f192039e1dbb380a258006fc0fde20f299b0bd7759fc0b0fb3596deaf24f` |
| standalone-AMD | `data.cpk::model/npc2/n5603_0.AMD` | `0x3E87C` | 1 | 5184 | `0179fdedb9267047d7fae2f6d8dc98399eb6dc25979538d61d74e8bb777f3c29` |
| standalone-AMD | `data.cpk::model/npc2/n5603_0.AMD` | `0x3FDDC` | 1 | 5184 | `cc5cefb1380cc85ce0dfccb314dd967a7c584771b0b9a8e396ac60cccfefb687` |
| standalone-AMD | `data.cpk::model/npc2/n5671_0.AMD` | `0x9E63C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/npc2/n5671_0.AMD` | `0x9E76C` | 1 | 17472 | `72fb374a9596ebb387d77e98182875d594138f591965a6e2414f848a0d2e2c6b` |
| standalone-AMD | `data.cpk::model/pack/bc001_c12.pac::bc001_c12.AMD` | `0x99CBC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/bc001_c12.pac::bc001_c12.AMD` | `0x99DEC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/bc001_c12.pac::bc001_c12.AMD` | `0x99E9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/bc001_c17.pac::bc001_c17.AMD` | `0x971DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/bc001_c17.pac::bc001_c17.AMD` | `0x9730C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/bc001_c17.pac::bc001_c17.AMD` | `0x973BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em003.pac::em003.AMD` | `0xD01C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em003.pac::em003.AMD` | `0x1157C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em003.pac::em003.AMD` | `0x15C74` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em003.pac::em003.AMD` | `0x15FEC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em003.pac::em003.AMD` | `0x1A54C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em00A.pac::em00A.AMD` | `0x39ADC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/pack/em00A.pac::em00A.AMD` | `0x39C0C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/pack/em017.pac::em017.AMD` | `0xCE9C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em017.pac::em017.AMD` | `0xD214` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em017.pac::em017.AMD` | `0x11774` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em017.pac::em017.AMD` | `0x15F2C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em017.pac::em017.AMD` | `0x1A48C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x5C95C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x5CA7C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x5CB2C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x5CBEC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x5D0F4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x5D214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x5D2C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01D.pac::em01D.AMD` | `0x5D384` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x5C95C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x5CA7C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x5CB2C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x5CBEC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x5D0F4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x5D214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x5D2C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01E.pac::em01E.AMD` | `0x5D384` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x5C95C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x5CA7C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x5CB2C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x5CBEC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x5D0F4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x5D214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x5D2C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em01F.pac::em01F.AMD` | `0x5D384` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x60DDC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x60EFC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x60FAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x6106C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x61574` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x61694` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x61744` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em020.pac::em020.AMD` | `0x61804` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac::em02C.AMD` | `0xC77C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac::em02C.AMD` | `0x10CDC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac::em02C.AMD` | `0x153D4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac::em02C.AMD` | `0x1574C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em02C.pac::em02C.AMD` | `0x19CAC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x3379C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x338BC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x3396C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x33A2C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x33B0C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x34234` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x34354` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x34404` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x344C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em032.pac::em032.AMD` | `0x345A4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x3379C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x338BC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x3396C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x33A2C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x33B0C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x34234` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x34354` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x34404` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x344C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em033.pac::em033.AMD` | `0x345A4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x3379C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x338BC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x3396C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x33A2C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x33B0C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x34234` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x34354` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x34404` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x344C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em034.pac::em034.AMD` | `0x345A4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x3563C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x3575C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x3580C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x358CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x359AC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x360D4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x361F4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x362A4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x36364` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em035.pac::em035.AMD` | `0x36444` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em040.pac::em040.AMD` | `0xC77C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em040.pac::em040.AMD` | `0xCAF4` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em040.pac::em040.AMD` | `0x11054` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em040.pac::em040.AMD` | `0x1580C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em040.pac::em040.AMD` | `0x19D6C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3439C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3459C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x346CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x347FC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x34A3C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x35174` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x35374` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x354A4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x355D4` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x35814` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x35CFC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x35E1C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x35F3C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3605C` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x36DB4` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x36ED4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x36FF4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x37114` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x37E6C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x37F8C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x380AC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x381CC` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x38F24` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x39044` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x39164` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x39284` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x39FDC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3A0FC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3A21C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3A33C` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3B2E4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3B4E4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3B614` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3B744` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3B984` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3C0BC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3C2BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3C3EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3C51C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04B.pac::em04B.AMD` | `0x3C75C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3439C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3459C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x346CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x347FC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x34A3C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x35174` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x35374` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x354A4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x355D4` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x35814` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x35CFC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x35E1C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x35F3C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3605C` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x36DB4` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x36ED4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x36FF4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x37114` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x37E6C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x37F8C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x380AC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x381CC` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x38F24` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x39044` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x39164` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x39284` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x39FDC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3A0FC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3A21C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3A33C` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3B2E4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3B4E4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3B614` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3B744` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3B984` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3C0BC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3C2BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3C3EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3C51C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04C.pac::em04C.AMD` | `0x3C75C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3439C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3459C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x346CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x347FC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x34A3C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x35174` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x35374` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x354A4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x355D4` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x35814` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x35CFC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x35E1C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x35F3C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3605C` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x36DB4` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x36ED4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x36FF4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x37114` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x37E6C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x37F8C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x380AC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x381CC` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x38F24` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x39044` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x39164` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x39284` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x39FDC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3A0FC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3A21C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3A33C` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3B2E4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3B4E4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3B614` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3B744` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3B984` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3C0BC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3C2BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3C3EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3C51C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04D.pac::em04D.AMD` | `0x3C75C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x346BC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x348BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x349EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x34B1C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x34D5C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x35494` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x35694` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x357C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x358F4` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x35B34` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3601C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3613C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3625C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3637C` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x370D4` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x371F4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x37314` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x37434` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3818C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x382AC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x383CC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x384EC` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x39244` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x39364` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x39484` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x395A4` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3A2FC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3A41C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3A53C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3A65C` | 1 | 2176 | `7838c5e993aecaf2e4d3994c39443478c6c3569ec0c2af66193f9c5b0f62cfec` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3B604` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3B804` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3B934` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3BA64` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3BCA4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3C3DC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3C5DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3C70C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3C83C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em04E.pac::em04E.AMD` | `0x3CA7C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em055.pac::em055.AMD` | `0xC19C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em055.pac::em055.AMD` | `0xC514` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em055.pac::em055.AMD` | `0x10A74` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em055.pac::em055.AMD` | `0x1522C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em055.pac::em055.AMD` | `0x1978C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x2E37C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x2E49C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x2EEE4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05B.pac::em05B.AMD` | `0x2F004` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x2E81C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x2E93C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x2F384` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05C.pac::em05C.AMD` | `0x2F4A4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x3111C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x3123C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x31C84` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05D.pac::em05D.AMD` | `0x31DA4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x2E15C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x2E27C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x2ECC4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05E.pac::em05E.AMD` | `0x2EDE4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x2EABC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x2EBDC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x2F624` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em05F.pac::em05F.AMD` | `0x2F744` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac::em06A.AMD` | `0xC03C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac::em06A.AMD` | `0x1059C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac::em06A.AMD` | `0x14C94` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac::em06A.AMD` | `0x1500C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em06A.pac::em06A.AMD` | `0x1956C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em080.pac::em080.AMD` | `0xCADC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em080.pac::em080.AMD` | `0x1103C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em080.pac::em080.AMD` | `0x15734` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em080.pac::em080.AMD` | `0x15AAC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em080.pac::em080.AMD` | `0x1A00C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em084.pac::em084.AMD` | `0x2C87C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/pack/em084.pac::em084.AMD` | `0x2C9AC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3A45C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3A65C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3A78C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3A8BC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3AAFC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3ADB4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3B4EC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3B6EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3B81C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3B94C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08A.pac::em08A.AMD` | `0x3BB8C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x40E7C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x4107C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x411AC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x412DC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x4151C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x417D4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x41F0C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x4210C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x4223C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x4236C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08B.pac::em08B.AMD` | `0x425AC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x40E7C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x4107C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x411AC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x412DC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x4151C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x417D4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x41F0C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x4210C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x4223C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x4236C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08C.pac::em08C.AMD` | `0x425AC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x42A1C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x42C1C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x42D4C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x42E7C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x430BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x43374` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x43AAC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x43CAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x43DDC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x43F0C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08D.pac::em08D.AMD` | `0x4414C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x4125C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x4145C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x4158C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x416BC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x418FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x41BB4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x422EC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x424EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x4261C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x4274C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08E.pac::em08E.AMD` | `0x4298C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x4165C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x4185C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x4198C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x41ABC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x41CFC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x41FB4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x426EC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x428EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x42A1C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x42B4C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em08F.pac::em08F.AMD` | `0x42D8C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x3451C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x3471C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x3484C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x3497C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x34BBC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x352F4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x354F4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x35624` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x35754` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x35994` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x360CC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x362CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x363FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x3652C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em090.pac::em090.AMD` | `0x3676C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x408DC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x40ADC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x40C0C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x40D3C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x40F7C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x416B4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x418B4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x419E4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x41B14` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x41D54` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x4248C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x4268C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x427BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x428EC` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em091.pac::em091.AMD` | `0x42B2C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3DB3C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3DD3C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3DE6C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3DF9C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3E1DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3E914` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3EB14` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3EC44` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3ED74` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3EFB4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3F6EC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3F8EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3FA1C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3FB4C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em092.pac::em092.AMD` | `0x3FD8C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em096.pac::em096.AMD` | `0xD7BC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em096.pac::em096.AMD` | `0x11D1C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em096.pac::em096.AMD` | `0x16414` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em096.pac::em096.AMD` | `0x1678C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em096.pac::em096.AMD` | `0x1ACEC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac::em0AC.AMD` | `0xC89C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac::em0AC.AMD` | `0xCC14` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac::em0AC.AMD` | `0x11174` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac::em0AC.AMD` | `0x1592C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0AC.pac::em0AC.AMD` | `0x19E8C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0AE.pac::em0AE.AMD` | `0x54FFC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0AE.pac::em0AE.AMD` | `0x5512C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0AE.pac::em0AE.AMD` | `0x551DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0AF.pac::em0AF.AMD` | `0x54FFC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0AF.pac::em0AF.AMD` | `0x5512C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0AF.pac::em0AF.AMD` | `0x551DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B0.pac::em0B0.AMD` | `0x54FFC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0B0.pac::em0B0.AMD` | `0x5512C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B0.pac::em0B0.AMD` | `0x551DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B1.pac::em0B1.AMD` | `0x551BC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0B1.pac::em0B1.AMD` | `0x552EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B1.pac::em0B1.AMD` | `0x5539C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B2.pac::em0B2.AMD` | `0x4CD9C` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0B2.pac::em0B2.AMD` | `0x4CECC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B2.pac::em0B2.AMD` | `0x4CF7C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B3.pac::em0B3.AMD` | `0x4F37C` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0B3.pac::em0B3.AMD` | `0x4F4AC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B3.pac::em0B3.AMD` | `0x4F55C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B4.pac::em0B4.AMD` | `0x4E1DC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0B4.pac::em0B4.AMD` | `0x4E30C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B4.pac::em0B4.AMD` | `0x4E3BC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B5.pac::em0B5.AMD` | `0x6229C` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0B5.pac::em0B5.AMD` | `0x623CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B5.pac::em0B5.AMD` | `0x6247C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B6.pac::em0B6.AMD` | `0x6203C` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em0B6.pac::em0B6.AMD` | `0x6216C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0B6.pac::em0B6.AMD` | `0x6221C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac::em0C1.AMD` | `0xCA3C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac::em0C1.AMD` | `0xCDB4` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac::em0C1.AMD` | `0x11314` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac::em0C1.AMD` | `0x15ACC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0C1.pac::em0C1.AMD` | `0x1A02C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac::em0D5.AMD` | `0xBC1C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac::em0D5.AMD` | `0xBF94` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac::em0D5.AMD` | `0x104F4` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac::em0D5.AMD` | `0x14CAC` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0D5.pac::em0D5.AMD` | `0x1920C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0D9.pac::em0D9.AMD` | `0x2BFBC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac::em0E9.AMD` | `0xD57C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac::em0E9.AMD` | `0xD8F4` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac::em0E9.AMD` | `0x11E54` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac::em0E9.AMD` | `0x1660C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em0E9.pac::em0E9.AMD` | `0x1AB6C` | 1 | 17472 | `18e0c0c1896a18d6c648cf22863d6ccc39773c0e70a59332ca243bb9182e4536` |
| standalone-AMD | `data.cpk::model/pack/em102.pac::em102.AMD` | `0x14C35C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em102.pac::em102.AMD` | `0x14C48C` | 1 | 17472 | `72fb374a9596ebb387d77e98182875d594138f591965a6e2414f848a0d2e2c6b` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7B74C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7B87C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7B96C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7BA9C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7BC7C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7BDAC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7BE6C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7BF1C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C16C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C28C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C35C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C42C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C4DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C58C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C63C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C6EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7C80C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7CBAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7CDEC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7CEAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7E20C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7F6C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7F7F4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7F8A4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7F9D4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7FB04` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7FC34` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7FD64` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7FE54` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x7FF84` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x80124` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x801E4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x80464` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x80594` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x806C4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x80784` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x808B4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x809E4` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x80AA4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x80B54` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x80D94` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x80EC4` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x820DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8220C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x822EC` | 1 | 17472 | `40d9f2b493a58aaf057ac8b7ac45cd7fdf9b59997cbd96ad1c233de1a06b82ac` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8684C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x86A2C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x86B5C` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x86C1C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x86CCC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x86E5C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8751C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x889F4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x88B24` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x88C04` | 1 | 17472 | `40d9f2b493a58aaf057ac8b7ac45cd7fdf9b59997cbd96ad1c233de1a06b82ac` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8D164` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8D344` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8D474` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8D534` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8D5E4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8D774` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8DE34` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8F24C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8F37C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8F46C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x8F54C` | 1 | 17472 | `40d9f2b493a58aaf057ac8b7ac45cd7fdf9b59997cbd96ad1c233de1a06b82ac` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x93AAC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x93C8C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x93DBC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x93E7C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x93F2C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x9417C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x9429C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x9436C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x9443C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x944EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x9459C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x9464C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x946FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em105.pac::em105.AMD` | `0x9481C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x62EB4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x62FE4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x63244` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x635B4` | 1 | 8320 | `bd3c936ef5f341a399c2e9c24881703258f3eb0a9ff21a6dfac657b4259c1c7e` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x65E04` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x65F44` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x66074` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x662D4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x66524` | 1 | 8320 | `bd3c936ef5f341a399c2e9c24881703258f3eb0a9ff21a6dfac657b4259c1c7e` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x6884C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x69624` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x69754` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x699B4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em10A.pac::em10A.AMD` | `0x69D24` | 1 | 8320 | `bd3c936ef5f341a399c2e9c24881703258f3eb0a9ff21a6dfac657b4259c1c7e` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xE38AC` | 1 | 8320 | `8d670282541b7bc46f50438bce3bec642a62a93a7e8fefc38e2e918647b5631b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xE5A5C` | 1 | 8320 | `8d670282541b7bc46f50438bce3bec642a62a93a7e8fefc38e2e918647b5631b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xE7C0C` | 1 | 2176 | `d5e87b52c684fb253de37b91db00dd4dd7d87c92f7b395e9b43abee7202e3023` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xE85BC` | 1 | 8320 | `8d670282541b7bc46f50438bce3bec642a62a93a7e8fefc38e2e918647b5631b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xEAE94` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xEAF44` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xEAFB4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xEB0E4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xEB194` | 3 | 44096 | `657e530d0fc5b1fbd63f0699e02547cc622f91b35a442598233deac42caf5d4e` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xF5FD4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xF68CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xF697C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xF69EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xF6B1C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0xF6BCC` | 3 | 44096 | `657e530d0fc5b1fbd63f0699e02547cc622f91b35a442598233deac42caf5d4e` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x101A0C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x101E60` | helper-inline | 2208 | `bf5e08db1b57e2e39b97a776b83bb87ffddb7cecbd3b3d181d2a45cb04412afa` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x102704` | 6 | 9616 | `a793b969da2ee1b0f60b16ab595ab12657cb25b223f61e80704fd18cf2f9dfec` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x102974` | 2 | 8992 | `4554c50046298c0af3c7b515d2ba957f12713c14d50ec97d9dbed9a2a5d7dc52` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x104D30` | helper-inline | 2208 | `bf5e08db1b57e2e39b97a776b83bb87ffddb7cecbd3b3d181d2a45cb04412afa` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x1056F4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x105DBC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x105E9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x105F4C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x105FBC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x10606C` | 3 | 17108 | `dcca5ca04d9d1796fe85b2a2687dd8070467374844a410c7e3cf7af32b4194c8` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x10AB94` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x10AC44` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x10ACB4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x10ADE4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x10AE94` | 3 | 44096 | `657e530d0fc5b1fbd63f0699e02547cc622f91b35a442598233deac42caf5d4e` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x115CD4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x1166EC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11674C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11679C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11688C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x1169CC` | 1 | 8320 | `8d670282541b7bc46f50438bce3bec642a62a93a7e8fefc38e2e918647b5631b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x118C9C` | 6 | 40592 | `644caae0980d6d71c5d8b86fcadde087ba520bad4b1b17cf16ebe3f5d9b337a9` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11967C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11972C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x1197DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11991C` | 1 | 8320 | `8d670282541b7bc46f50438bce3bec642a62a93a7e8fefc38e2e918647b5631b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11BACC` | 1 | 8320 | `8d670282541b7bc46f50438bce3bec642a62a93a7e8fefc38e2e918647b5631b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11DC7C` | 1 | 2176 | `d5e87b52c684fb253de37b91db00dd4dd7d87c92f7b395e9b43abee7202e3023` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x11E62C` | 1 | 8320 | `8d670282541b7bc46f50438bce3bec642a62a93a7e8fefc38e2e918647b5631b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x1207DC` | 1 | 8320 | `8d670282541b7bc46f50438bce3bec642a62a93a7e8fefc38e2e918647b5631b` |
| standalone-AMD | `data.cpk::model/pack/em115.pac::em115.AMD` | `0x12296C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em120.pac::em120.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em121.pac::em121.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em122.pac::em122.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em123.pac::em123.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em124.pac::em124.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em125.pac::em125.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em126.pac::em126.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em127.pac::em127.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em128.pac::em128.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB311C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB391C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB3AAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB4474` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB4C74` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB4E04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB540C` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB5C0C` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB5D9C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB5ECC` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB6884` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB7084` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB7214` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB7BDC` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB83DC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB856C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB8B74` | 3 | 1756 | `4300844768d72a2ad100575244bae1dc6b4b4e9d888f9d8ab96ed3c346f7a3a0` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB9374` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB9504` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em129.pac::em129.AMD` | `0xB9634` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x3451C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x3471C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x3484C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x3497C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x34BBC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x352F4` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x354F4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x35624` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x35754` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x35994` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x360CC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x362CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x363FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x3652C` | 4 | 4 | `9f076b7eb7fdc0311cd3208cdbbebbf8014dd3a05e35191c96947b358a362b40` |
| standalone-AMD | `data.cpk::model/pack/em134.pac::em134.AMD` | `0x3676C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x339DC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x33AFC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x33BAC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x33C6C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x33D4C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x34474` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x34594` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x34644` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x34704` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em158.pac::em158.AMD` | `0x347E4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em15A.pac::em15A.AMD` | `0x4E19C` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/pack/em15A.pac::em15A.AMD` | `0x4E2CC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/pack/em15A.pac::em15A.AMD` | `0x4E37C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps004.AMD` | `0x3C0FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps004.AMD` | `0x3C1AC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps004.AMD` | `0x3C774` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps004.AMD` | `0x3C824` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps006.AMD` | `0x2BD1C` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/persona/ps006.AMD` | `0x2BE4C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps006.AMD` | `0x2BEFC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps00A.AMD` | `0x2595C` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/persona/ps00A.AMD` | `0x25D84` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps00A.AMD` | `0x25E34` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps01A.AMD` | `0x3671C` | 2 | 16848 | `af6363d61ccc06d3638b2f800380db374f045f993760403a8aeee9e723f4f09d` |
| standalone-AMD | `data.cpk::model/persona/ps01A.AMD` | `0x3AA0C` | 2 | 16848 | `af6363d61ccc06d3638b2f800380db374f045f993760403a8aeee9e723f4f09d` |
| standalone-AMD | `data.cpk::model/persona/ps030.AMD` | `0x3109C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps030.AMD` | `0x311CC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps031.AMD` | `0x3523C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps03E.AMD` | `0x29DDC` | 2 | 2528 | `a4690df2435a82789f676895665f908d03c6cbc87255d782246b39a9f4179c05` |
| standalone-AMD | `data.cpk::model/persona/ps04C.AMD` | `0x3AB4C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps04C.AMD` | `0x3AC6C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps04C.AMD` | `0x3AFE4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps04C.AMD` | `0x3B104` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps058.AMD` | `0x353BC` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/persona/ps058.AMD` | `0x35674` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/persona/ps059.AMD` | `0x3AA7C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps059.AMD` | `0x3ABAC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps059.AMD` | `0x3AF34` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps05F.AMD` | `0x32EDC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps064.AMD` | `0x3E7FC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps069.AMD` | `0x378BC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/persona/ps071.AMD` | `0x48C1C` | 1 | 17472 | `10fd44499dff6e87bb9ce7fd5856f4083c8dbb4903a07155e0c8ca1c96d3d6df` |
| standalone-AMD | `data.cpk::model/persona/ps071.AMD` | `0x4D17C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps071.AMD` | `0x4D4F4` | 1 | 17472 | `10fd44499dff6e87bb9ce7fd5856f4083c8dbb4903a07155e0c8ca1c96d3d6df` |
| standalone-AMD | `data.cpk::model/persona/ps071.AMD` | `0x51A54` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x154FC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x1562C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x15AD4` | 4 | 4 | `7aa8ca4a02506da9133d8f889678b76f716ce45d02e22fdb7b70a15e56a0eff8` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x15C04` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x15F8C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x160BC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x16444` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x16574` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x168FC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x16A2C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x16DB4` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps083.AMD` | `0x16EE4` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps087.AMD` | `0x2C1AC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps087.AMD` | `0x2C25C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps092.AMD` | `0x39BBC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps092.AMD` | `0x39CFC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps092.AMD` | `0x39E2C` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/persona/ps092.AMD` | `0x3A274` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps092.AMD` | `0x3A3B4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps092.AMD` | `0x3A4E4` | 4 | 4 | `fb5e512425fc9449316ec95969ebe71e2d576dbab833d61e2a5b9330fd70ee02` |
| standalone-AMD | `data.cpk::model/persona/ps09E.AMD` | `0x34D9C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps0B9.AMD` | `0x40FDC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps0B9.AMD` | `0x41294` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps0C0.AMD` | `0x438CC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x46FDC` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x473C4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps0C1.AMD` | `0x4782C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0C2.AMD` | `0x4CD5C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x4F9CC` | 1 | 17472 | `3ae6c24a479b079089abb6d35399546a716e9cebaec9da5efae679146a092cd0` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x544FC` | 1 | 17472 | `3ae6c24a479b079089abb6d35399546a716e9cebaec9da5efae679146a092cd0` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x5902C` | 1 | 17472 | `3ae6c24a479b079089abb6d35399546a716e9cebaec9da5efae679146a092cd0` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x5DB5C` | 1 | 17472 | `3ae6c24a479b079089abb6d35399546a716e9cebaec9da5efae679146a092cd0` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x6268C` | 1 | 17472 | `3ae6c24a479b079089abb6d35399546a716e9cebaec9da5efae679146a092cd0` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x66D74` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0C3.AMD` | `0x66FDC` | 1 | 17472 | `3ae6c24a479b079089abb6d35399546a716e9cebaec9da5efae679146a092cd0` |
| standalone-AMD | `data.cpk::model/persona/ps0C4.AMD` | `0x454EC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0C5.AMD` | `0x46FAC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0C6.AMD` | `0x469CC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0C7.AMD` | `0x3F32C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0CA.AMD` | `0x410BC` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/persona/ps0CA.AMD` | `0x41734` | 4 | 4 | `e8613f5a5bc9f9feeda32a8e7c80b69dd4878e47b6a91723fb15eb84236b6a2b` |
| standalone-AMD | `data.cpk::model/persona/ps0CA.AMD` | `0x41C2C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0CB.AMD` | `0x3D63C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0CC.AMD` | `0x3FFFC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0CD.AMD` | `0x4EA4C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x5EBBC` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x5EC6C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x5EEB4` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x5F29C` | 4 | 4 | `df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119` |
| standalone-AMD | `data.cpk::model/persona/ps0CF.AMD` | `0x5F704` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x5AFDC` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x5D1F4` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x5F8A4` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x61ABC` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x6416C` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x66384` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x68A34` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x6AC4C` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x6D2FC` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x6F514` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x7172C` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x73944` | 3 | 8176 | `5279f54b715d63f386db9ced1bc375c8ec5e3734c1d67335249575b6fb8d1d58` |
| standalone-AMD | `data.cpk::model/persona/ps0D0.AMD` | `0x75BDC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0D1.AMD` | `0x541CC` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0D2.AMD` | `0x4B92C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0D4.AMD` | `0x4303C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0D5.AMD` | `0x5646C` | 4 | 4 | `9d9f290527a6be626a8f5985b26e19b237b44872b03631811df4416fc1713178` |
| standalone-AMD | `data.cpk::model/persona/ps0E9.AMD` | `0x39ADC` | 1 | 17472 | `f47b19ceb353b205264adf02078ac93a529d98bdd0e40a1ab057716e7a912310` |
| standalone-AMD | `data.cpk::model/persona/ps0EE.AMD` | `0x3275C` | 1 | 8320 | `b9e6081597d32c63fc43f986468aa113dd552ccaca742c04ef11613160771dcf` |
| standalone-AMD | `data.cpk::model/persona/ps0F6.AMD` | `0x3467C` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/persona/ps0F6.AMD` | `0x34934` | 4 | 4 | `dc765660b06ee03dd16fd7ca5b957e8c805161ac2c4af28c5a100ab2ab432ca1` |
| standalone-AMD | `data.cpk::model/symbol/es001.AMD` | `0x2FEEC` | 3 | 6224 | `c44d551dd3f53f9dc2786ef428df607689623fe57a07828079f9e8164815d725` |
| standalone-AMD | `data.cpk::model/symbol/es002.AMD` | `0x2F28C` | 3 | 6224 | `c44d551dd3f53f9dc2786ef428df607689623fe57a07828079f9e8164815d725` |

## Source receipts and limits

The semantic/header pass covered585 distinct members and all129 distinct adjunct AMDs in88.67 seconds, zero exceptions. It proves declared bounds, hashes, ordinary grammar and no deeper attached-effect children in the reached single-member AMD models; it is not an execution/render witness. The core TRCK weapon.track identity is separately pinned in [adjacent discovery](m8f-discovery-boundaries.md).

| Private reproducibility receipt | SHA-256 |
|---|---|
| amd-effects.json | `49815f5ba77f238b015db5cd45f05147a831cb01c8676602ece91c5437ec56f9` |
| amd-semantics.json | `43092fde47e8e2d0cad1b965c0c82708bccc86dba49906ba981adacedafc0dc9` |
| amd-stats.json | `394244f51af1375f401a04840503f689a1bc4df85d60505ea4bfd9e9438cff23` |
| amd-nested-dependencies.json | `70379e8b6651672f943789abfdb37aeb4db4721a1c46293b33059c63283aa3c0` |
| amd_effects.py | `44be23f185cc532a02bf78886b51298bf67e6384a1d89ce0374275f55362e715` |
| amd_semantics.py | `9218eff920dff5bfcdcd7d5bc2c248fa7151ae78a0524e4c852d09aa27ea3a6d` |
| amd_nested.py | `c450b6ca20e26ab2a4608a88fd9e9a3a15e823d73f528a4213d7fb3d68658910` |

[Wire/ownership/witness contract](m8f-amd-effects.md). Unrecognized unnamed containers, legacy tool models, exact ribbon backend and EDGE/additional-motion shader composition remain explicitly OPEN; neither signature discovery nor a successful bounded decode licenses a no-op renderer.

## Combined dependency totals and added texture grammar receipt

Across the core-root and added AMD-EPL closures:710 P2A spans/44 identities,189 TLP0/23,2522 adjunct3 models/530 and106 helper-inline models/24. Models together are2628 spans/554 identities. Eight added P2A spans use six payload identities,five already present in the core; the single added TLP is also an existing core identity. These totals retain logical duplicates and are not extra root files.

The added texture pass re-parsed all six P2A identities and the one TLP through the same bounded grammar,including every copied frame/optional array and texture slice. Zero exceptions,28.82 seconds. It also ran the already specified raw-MD5/HFLC binding lookup on reached image slices. Format support and actual image/VFS readiness remain distinct.

| Receipt | SHA-256 |
|---|---|
| amd-texture-grammars.json | `2a49620d84b6a9df78b2788821ec790dea7b23c6f61bcd57cbf3960336d0acdb` |
| combined-counts.json | `c743c3b99f1e67c2d22fd77655c2a666dd8b177e5a334dfa509fe73b24fdbe22` |
| track-image.json | `178ee2b76c53ec0d5f6770311b1f7bc3495e31e651d4ec6298e76fd34f63bd8b` |

The ten fixed-name z0 image copies and two complete hashes are in the [TRCK binding subsection](m8f-amd-effects.md#shared-track-image-and-source-boundary). The six exact additional viewer targets are [W13..W18](m8f-amd-witnesses.md). All109 ADDMOT members/71 identities have243 unique name-to-wire-binding resolutions across10 data.cpk models:146 bone4B,97 layer98; the [source playback contract](m8f-additional-motion.md) seals the complete binding receipt and specifies both compositions.


Explicit child-L hashes are catalogued in the [copied-root census](m8f-copied-roots.md):434 copied EPL roots/149 raw identities;535 copied TRCK roots/256,or544/257 including the nine standalone copies. Join its complete member-to-child mapping with this manifest for exact parent/CPK attribution. Zero-row selected sets hash the empty byte stream,consistent with the stated row-plus-LF serialization; movie/sysdat are not hashed as a synthetic blank row.

